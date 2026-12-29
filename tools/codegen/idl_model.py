"""Single-pass IDL front end for the static C++ generator. No external preprocessor."""
import hashlib
import re
from dataclasses import dataclass, field
from pathlib import Path

TOKEN = re.compile(r'::|[A-Za-z_]\w*|0[xX][0-9a-fA-F]+|\d+|"(?:\\.|[^"\\])*"|[^\s]', re.ASCII)
COMMENTS = re.compile(r'"(?:\\.|[^"\\])*"|//[^\n]*|/\*.*?\*/', re.S)
CPP = set("""alignas alignof and and_eq asm auto bitand bitor bool break case catch char char16_t char32_t
class compl const constexpr const_cast continue decltype default delete do double dynamic_cast else enum
explicit export extern false float for friend goto if inline int long mutable namespace new noexcept not
not_eq nullptr operator or or_eq private protected public register reinterpret_cast return short signed
sizeof static static_assert static_cast struct switch template this thread_local throw true try typedef
typeid typename union unsigned using virtual void volatile wchar_t while xor xor_eq std""".split())
PRIMITIVES = {"boolean": "bool", "char": "char", "wchar": "char16_t", "octet": "std::uint8_t",
              "float": "float", "double": "double", "short": "std::int16_t",
              "unsigned short": "std::uint16_t", "long": "std::int32_t",
              "unsigned long": "std::uint32_t", "long long": "std::int64_t",
              "unsigned long long": "std::uint64_t"}
for width in (8, 16, 32, 64):
    for prefix in ("int", "uint"):
        PRIMITIVES[f"{prefix}{width}"] = f"std::{prefix}{width}_t"


def sources(paths, includes):
    seen, active = set(), set()
    def visit(path):
        path = path.resolve(strict=True)
        if path in active:
            raise ValueError(f"cyclic include: {path}")
        if path in seen:
            return ""
        if len(active) >= 64 or len(seen) >= 512 or path.stat().st_size > 1048576:
            raise ValueError("IDL source limit exceeded")
        active.add(path)
        seen.add(path)
        raw = path.read_text(encoding="utf-8-sig")
        raw = COMMENTS.sub(lambda m: m[0] if m[0][0] == '"' else " " + "\n"*m[0].count("\n"), raw)
        lines = []
        for i, line in enumerate(raw.splitlines(), 1):
            if not line.lstrip().startswith("#"):
                lines.append(line)
                continue
            if re.fullmatch(r"\s*#\s*pragma\s+once\s*", line):
                continue
            m = re.fullmatch(r'\s*#\s*include\s*(?:"([^"]+)"|<([^>]+)>)\s*', line)
            if not m:
                raise ValueError(f"{path}:{i}: unsupported directive")
            name = Path(m[1] or m[2])
            roots = ([path.parent] if m[1] else []) + includes
            for base in roots:
                candidate = (base / name).resolve()
                if not name.is_absolute() and candidate.is_relative_to(base.resolve()) and candidate.is_file():
                    lines.append(visit(candidate))
                    break
            else:
                raise ValueError(f"{path}:{i}: include not found: {name}")
        active.remove(path)
        return "\n".join(lines) + "\n"
    text = "".join(visit(path) for path in paths)
    if len(text.encode()) > 1048576:
        raise ValueError("expanded IDL exceeds 1 MiB")
    return text, sorted(seen)


@dataclass(frozen=True)
class Type:
    kind: str
    args: tuple = ()
    bound: int = 0


@dataclass
class Member:
    name: str
    type: Type
    id: int
    annotations: dict
    cases: tuple = ()


@dataclass
class Decl:
    kind: str
    name: str
    annotations: dict
    members: list = field(default_factory=list)
    base: str = ""
    target: Type = None
    values: dict = field(default_factory=dict)

    @property
    def ext(self):
        return next((x for x in ("mutable", "final", "appendable") if x in self.annotations), "appendable")


class Parser:
    def __init__(self, source):
        self.source = source
        self.tokens = list(TOKEN.finditer(source))
        self.i = 0
        self.scope = []
        self.declarations = {}
        self.constants = {}
        self.defaults = {}

    def peek(self):
        return self.tokens[self.i][0] if self.i < len(self.tokens) else ""

    def pop(self):
        if not self.peek():
            raise ValueError("unexpected end of IDL")
        self.i += 1
        return self.tokens[self.i-1][0]

    def accept(self, word):
        if self.peek() == word:
            self.i += 1
            return True
        return False

    def need(self, word):
        if not self.accept(word):
            raise ValueError(f"expected {word!r}, got {self.peek()!r}")

    def ident(self):
        name = self.pop()
        if not re.fullmatch("[A-Za-z][A-Za-z_0-9]*", name) or "__" in name or name in CPP:
            raise ValueError(f"invalid or reserved C++ identifier {name!r}")
        return name

    def qualified(self, symbols):
        absolute = self.accept("::")
        parts = [self.ident()]
        while self.accept("::"):
            parts.append(self.ident())
        for n in range(0 if absolute else len(self.scope), -1, -1):
            name = "::".join(self.scope[:n] + parts)
            if name in symbols:
                return name
        raise ValueError("unknown name " + "::".join(parts))

    def number(self):
        sign = -1 if self.accept("-") else 1
        if self.peek()[:1].isdigit():
            return sign * int(self.pop(), 0)
        return sign * self.constants[self.qualified(self.constants)]

    def bound(self):
        value = self.number()
        if not 0 < value <= 0xffffffff:
            raise ValueError("invalid collection bound")
        return value

    def annotations(self, allowed):
        out = {}
        while self.accept("@"):
            key = self.pop()
            value = True
            if self.accept("("):
                if key in ("extensibility", "autoid"):
                    value = self.pop().lower()
                elif self.peek().lower() in ("true", "false"):
                    value = self.pop().lower() == "true"
                else:
                    value = self.number()
                self.need(")")
            if key == "extensibility":
                key, value = value, True
            if key not in allowed or key in out:
                raise ValueError(f"invalid or unsupported annotation @{key}")
            out[key] = value
        if len(set(out) & {"final", "appendable", "mutable"}) > 1:
            raise ValueError("conflicting extensibility")
        return out

    def type(self):
        word = self.peek()
        if word in ("string", "wstring"):
            self.pop()
            if not self.accept("<"):
                return Type(word)
            bound = self.bound()
            self.need(">")
            return Type(word, (), bound)
        if word in ("sequence", "map"):
            self.pop()
            self.need("<")
            args = [self.type()]
            if word == "map":
                self.need(",")
                args.append(self.type())
            bound = self.bound() if self.accept(",") else 0
            self.need(">")
            return Type(word, tuple(args), bound)
        if word == "unsigned" or word in PRIMITIVES:
            key = self.pop()
            if key == "unsigned":
                key += " " + self.pop()
            if key.endswith("long") and self.accept("long"):
                key += " long"
            if key not in PRIMITIVES:
                raise ValueError("unsupported primitive " + key)
            return Type(key)
        return Type(self.qualified(self.declarations))

    def declarator(self, base):
        name = self.ident()
        dims = []
        while self.accept("["):
            dims.append(self.bound())
            self.need("]")
        return name, Type("array", (base, *dims)) if dims else base

    def members(self, decl):
        return (self.members(self.declarations[decl.base]) if decl.base else []) + decl.members

    def aggregate(self, d):
        if d.kind == "union":
            self.need("switch")
            self.need("(")
            d.target = self.type()
            self.need(")")
            if d.ext == "mutable":
                raise ValueError("mutable union support is not available")
        elif self.accept(":"):
            d.base = self.qualified(self.declarations)
            parent = self.declarations[d.base]
            if parent.kind != "struct" or parent.ext != d.ext or parent.ext == "final":
                raise ValueError("invalid base or extensibility")
        self.need("{")
        inherited = self.members(d)
        ids, names, labels = {m.id for m in inherited}, {m.name for m in inherited}, set()
        next_id = max(ids, default=0 if d.kind == "union" else -1) + 1
        while not self.accept("}"):
            cases = []
            if d.kind == "union":
                while self.peek() in ("case", "default"):
                    if self.pop() == "default":
                        label = None
                    elif self.peek().lower() in ("true", "false"):
                        label = int(self.pop().lower() == "true")
                    else:
                        label = self.number()
                    self.need(":")
                    if label in labels:
                        raise ValueError("duplicate union label")
                    labels.add(label)
                    cases.append(label)
                if not cases:
                    raise ValueError("missing union case")
            ann = self.annotations({"id", "key", "optional", "must_understand"})
            if ann.get("optional") and (ann.get("key") or cases):
                raise ValueError("invalid optional member")
            base = self.type()
            while True:
                name, typ = self.declarator(base)
                mid = ann.get("id", next_id)
                if "id" not in ann and d.annotations.get("autoid") in (True, "hash"):
                    mid = int.from_bytes(hashlib.md5(name.encode(), usedforsecurity=False).digest()[:4], "little") & 0xfffffff
                if mid in ids or name in names or not 0 <= mid < 2**28:
                    raise ValueError(f"duplicate or invalid member {name}")
                ids.add(mid)
                names.add(name)
                next_id = mid + 1
                d.members.append(Member(name, typ, mid, ann, tuple(cases)))
                if cases or not self.accept(","):
                    break
            self.need(";")
        if not d.members:
            raise ValueError("empty aggregate")

    def definitions(self):
        while self.peek() and self.peek() != "}":
            ann = self.annotations({"autoid","final","appendable","mutable","bit_bound","nested"})
            kind = self.pop()
            if kind == "module":
                self.scope.append(self.ident())
                previous = self.defaults
                self.defaults = dict(previous, **ann)
                self.need("{")
                self.definitions()
                self.need("}")
                self.scope.pop()
                self.defaults = previous
            elif kind == "const":
                self.type()
                name = "::".join(self.scope + [self.ident()])
                self.need("=")
                self.constants[name] = self.number()
            else:
                target = self.type() if kind == "typedef" else None
                name, target = self.declarator(target) if target else (self.ident(), None)
                full = "::".join(self.scope + [name])
                if full in self.declarations:
                    raise ValueError("duplicate type " + full)
                if not set(ann) & {"mutable","appendable","final"}:
                    ann.update({k:v for k,v in self.defaults.items() if k in ("mutable","appendable","final")})
                if "autoid" in self.defaults:
                    ann.setdefault("autoid",self.defaults["autoid"])
                d = Decl(kind, full, ann, target=target)
                if kind in ("struct","union"):
                    self.aggregate(d)
                elif kind in ("enum","bitmask"):
                    self.need("{")
                    value = 0
                    bits = ann.get("bit_bound",32)
                    if not 1 <= bits <= (32 if kind=="enum" else 64):
                        raise ValueError("invalid bit bound")
                    while True:
                        key = "value" if kind=="enum" else "position"
                        item = self.annotations({key})
                        value = item.get(key,value)
                        literal = self.ident()
                        if literal in d.values or value in d.values.values() or not 0 <= value < (2**bits if kind=="enum" else bits):
                            raise ValueError("invalid enum or bitmask literal")
                        d.values[literal] = value
                        self.constants[full+"::"+literal] = value
                        self.constants["::".join(self.scope+[literal])] = value
                        value += 1
                        if not self.accept(",") or self.peek()=="}":
                            break
                    self.need("}")
                elif kind != "typedef":
                    raise ValueError("unsupported definition " + kind)
                self.declarations[full] = d
            self.need(";")

    def parse(self):
        try:
            self.definitions()
            if self.peek() or not self.declarations:
                raise ValueError("invalid document")
            return self
        except ValueError as exc:
            offset = self.tokens[min(self.i, len(self.tokens)-1)].start() if self.tokens else 0
            raise ValueError(f"expanded IDL line {self.source.count(chr(10),0,offset)+1}: {exc}") from exc
