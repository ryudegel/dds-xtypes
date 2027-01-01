# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Single-pass IDL front end for the static C++ generator. No external preprocessor."""
import hashlib
import json
import math
import re
from dataclasses import dataclass, field
from pathlib import Path

TOKEN = re.compile(r'::|[A-Za-z_]\w*|0[xX][0-9a-fA-F]+|(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?|"(?:\\.|[^"\\])*"|[^\s]', re.ASCII)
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


def sources(paths, includes, defines=(), *, trace=None):
    macros = {}
    remaining = 1048576

    def define(name, value):
        if not re.fullmatch(r"[a-zA-Z_]\w*", name, re.ASCII) or (name in macros and macros[name] != value):
            raise ValueError("invalid or conflicting macro " + name)
        macros[name] = value

    for item in defines:
        name, sep, value = item.partition("=")
        define(name, value if sep else "1")

    def expand(line, stack=()):
        nonlocal remaining
        pieces = []
        for token in TOKEN.findall(line):
            if token in macros:
                if token in stack or len(stack) >= 64:
                    raise ValueError("recursive macro " + token)
                remaining -= 1
                if remaining < 0:
                    raise ValueError("macro expansion limit")
                pieces.append(expand(macros[token], stack + (token,)))
            else:
                remaining -= len(token) + 1
                if remaining < 0:
                    raise ValueError("expanded IDL exceeds 1 MiB")
                pieces.append(token)
        return " ".join(pieces)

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
        lines, conditions = [], []
        enabled = True
        for i, line in enumerate(raw.splitlines(), 1):
            if not line.lstrip().startswith("#"):
                if enabled:
                    lines.append(expand(line) if macros else line)
                    if trace is not None:
                        trace["lines"].append(path)
                continue
            directive = line.lstrip()[1:].strip()
            cond = re.fullmatch(r"(ifdef|ifndef)\s+(\w+)", directive)
            if cond:
                conditions.append((enabled, False))
                enabled = enabled and ((cond[2] in macros) == (cond[1] == "ifdef"))
                continue
            if directive in ("else", "endif"):
                if not conditions:
                    raise ValueError(f"{path}:{i}: unmatched {directive}")
                parent, alternate = conditions.pop()
                if directive == "else":
                    if alternate:
                        raise ValueError("duplicate #else")
                    conditions.append((parent, True))
                    enabled = parent and not enabled
                else:
                    enabled = parent
                continue
            if not enabled:
                continue
            definition = re.fullmatch(r"define\s+(\w+)(?:\s+(.*))?", directive)
            if definition:
                define(definition[1], definition[2] or "")
                continue
            undef = re.fullmatch(r"undef\s+(\w+)", directive)
            if undef:
                macros.pop(undef[1], None)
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
                    if trace is not None:
                        trace["edges"].append((len(trace["lines"]),path,candidate))
                    lines.append(visit(candidate))
                    if trace is not None:
                        trace["lines"].append(path)  # newline after included text
                    break
            else:
                raise ValueError(f"{path}:{i}: include not found: {name}")
        if conditions:
            raise ValueError(f"{path}: missing #endif")
        if trace is not None and not lines:
            trace["lines"].append(path)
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


def check_integer(kind,value):
    legacy={"octet":"uint8","short":"int16","long":"int32","long long":"int64",
            "unsigned short":"uint16","unsigned long":"uint32","unsigned long long":"uint64"}
    match=re.fullmatch(r"(u?)int(8|16|32|64)",legacy.get(kind,kind))
    if match:
        unsigned=bool(match[1])
        limit=1 << (int(match[2]) if unsigned else int(match[2])-1)
        minimum=0 if unsigned else -limit
        if not minimum <= value < limit:
            raise ValueError(f"{kind} constant out of range: {value}")


class Parser:
    def __init__(self, source):
        self.source = source
        self.tokens = list(TOKEN.finditer(source))
        self.i = 0
        self.scope = []
        self.declarations = {}
        self.forwards = {}
        self.forward_names = {}
        self.custom = {}
        self.constants = {}
        # 암시적 열거 리터럴과 명시적 상수 선언을 분리한다.
        self.xml_events = []
        self.const_decls = {}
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
        name = self.pop().removeprefix("_")  # IDL escaped identifier
        if not re.fullmatch("[A-Za-z][A-Za-z_0-9]*", name) or "__" in name:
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
        value = self.constants[self.qualified(self.constants)]
        if type(value) is not int:
            raise ValueError("integer constant expected")
        return sign * value

    def bound(self):
        value = self.number()
        if not 0 < value <= 0xffffffff:
            raise ValueError("invalid collection bound")
        return value

    def literal(self, typ):
        if typ.kind == "string":
            value = self.pop()
            if not value.startswith('"') or len(value) < 2:
                raise ValueError("string annotation literal expected")
            return json.loads(value)
        if typ.kind == "boolean":
            value = self.pop().lower()
            if value not in ("true", "false"):
                raise ValueError("boolean annotation literal expected")
            return value == "true"
        return self.number()

    def annotation_definition(self):
        self.need("@")
        self.need("annotation")
        name = "::".join(self.scope + [self.ident()])
        if name in self.custom or name in self.declarations:
            raise ValueError("duplicate annotation " + name)
        params = {}
        self.need("{")
        while not self.accept("}"):
            typ = self.type()
            if typ.kind not in (set(PRIMITIVES) - {"float","double","char","wchar"}) | {"string"}:
                raise ValueError("unsupported annotation parameter")
            key = self.ident()
            if key in params:
                raise ValueError("duplicate annotation parameter")
            params[key] = (typ, self.literal(typ) if self.accept("default") else None)
            self.need(";")
        self.need(";")
        self.custom[name] = params

    def annotation_arguments(self, name):
        params = self.custom[name]
        values = {}
        if self.accept("(") and not self.accept(")"):
            while True:
                if self.i+1 < len(self.tokens) and self.tokens[self.i+1][0] == "=":
                    key = self.ident()
                    self.need("=")
                elif len(params) == 1:
                    key = next(iter(params))
                else:
                    raise ValueError("named annotation parameter expected")
                if key not in params or key in values:
                    raise ValueError("unknown or duplicate annotation parameter " + key)
                values[key] = self.literal(params[key][0])
                if not self.accept(","):
                    break
            self.need(")")
        for key, (_, default) in params.items():
            if values.setdefault(key, default) is None:
                raise ValueError("missing annotation parameter " + key)
        return values

    def annotations(self, allowed):
        out = {}
        while self.accept("@"):
            if self.peek() not in allowed and self.peek() != "extensibility":
                key = "@" + self.qualified(self.custom)
                if key in out:
                    raise ValueError("duplicate annotation " + key)
                out[key] = self.annotation_arguments(key[1:])
                continue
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
        return Type(self.qualified(self.declarations | self.forwards) if self.forwards else self.qualified(self.declarations))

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

        elif self.accept(":"):
            d.base = self.qualified(self.declarations)
            parent = self.declarations[d.base]
            if parent.kind != "struct" or parent.ext != d.ext or parent.ext == "final":
                raise ValueError("invalid base or extensibility")
        self.need("{")
        inherited = self.members(d)
        ids, names, labels = {m.id for m in inherited}, {m.name for m in inherited}, set()
        if d.kind == "union":
            ids.add(0)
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
            ann = self.annotations({"id", "key", "optional", "must_understand", "external"})
            if ann.get("optional") and (ann.get("key") or cases):
                raise ValueError("invalid optional member")
            if cases and ann.get("key"):
                raise ValueError("union branch cannot be a key")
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
            if self.peek() == "@" and self.i+1 < len(self.tokens) and self.tokens[self.i+1][0] == "annotation":
                self.annotation_definition()
                continue
            start = self.tokens[self.i].start()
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
                typ = self.type()
                name = "::".join(self.scope + [self.ident()])
                self.need("=")
                if name in self.constants:
                    raise ValueError("duplicate constant " + name)
                literal_start = self.i
                actual = typ
                while actual.kind in self.declarations and self.declarations[actual.kind].kind=="typedef":
                    actual = self.declarations[actual.kind].target
                reference = (actual.kind in ("string","double","float","boolean") and
                             self.peek().lower() not in ("true","false") and
                             re.match(r"^(?:[a-zA-Z_]|::)",self.peek()))
                if reference:
                    ref = self.qualified(self.const_decls)
                    source_type = self.const_decls[ref][0]
                    while source_type.kind in self.declarations and self.declarations[source_type.kind].kind=="typedef":
                        source_type = self.declarations[source_type.kind].target
                    if actual.kind != source_type.kind:
                        raise ValueError("constant type mismatch")
                    value = self.constants[ref]
                    if actual.kind=="string" and actual.bound and len(value.encode("utf-8"))>actual.bound:
                        raise ValueError("string literal exceeds bound")
                elif actual.kind in ("double","float"):
                    sign = -1 if self.accept("-") else 1
                    if sign == 1:
                        self.accept("+")
                    token = self.pop()
                    if not re.fullmatch(r"(?:\d+\.\d*|\.\d+|\d+)(?:[eE][+-]?\d+)?",token):
                        raise ValueError("floating literal expected")
                    value = sign * float(token)
                    if not math.isfinite(value) or (actual.kind=="float" and abs(value)>3.4028234663852886e38):
                        raise ValueError("floating literal out of range")
                elif actual.kind=="boolean":
                    value = self.literal(actual)
                elif actual.kind=="string":
                    value = self.literal(actual)
                    if actual.bound and len(value.encode("utf-8"))>actual.bound:
                        raise ValueError("string literal exceeds bound")
                else:
                    value = self.number()
                    check_integer(actual.kind,value)
                self.constants[name] = value
                spelling = "".join(tok[0] for tok in self.tokens[literal_start:self.i])
                if reference:
                    spelling = self.const_decls[ref][1]
                self.const_decls[name] = (typ, spelling)
                self.xml_events.append((start,"const",name))
            else:
                target = self.type() if kind == "typedef" else None
                name, target = self.declarator(target) if target else (self.ident(), None)
                full = "::".join(self.scope + [name])
                if full in self.forwards and self.forwards[full] != kind:
                    raise ValueError("inconsistent forward declaration " + full)
                if full in self.declarations:
                    raise ValueError("duplicate type " + full)
                if not set(ann) & {"mutable","appendable","final"}:
                    ann.update({k:v for k,v in self.defaults.items() if k in ("mutable","appendable","final")})
                if "autoid" in self.defaults:
                    ann.setdefault("autoid",self.defaults["autoid"])
                d = Decl(kind, full, ann, target=target)
                if kind in ("struct","union"):
                    if self.accept(";"):
                        self.xml_events.append((start,"forward",full))
                        self.forward_names[full] = kind
                        self.forwards[full] = kind
                        continue
                    self.forwards[full] = kind
                    self.aggregate(d)
                    del self.forwards[full]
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
                self.xml_events.append((start,"type",full))
            self.need(";")

    def parse(self):
        try:
            self.definitions()
            if self.forwards:
                raise ValueError("unresolved forward declaration " + next(iter(self.forwards)))
            if self.peek() or not (self.declarations or self.const_decls):
                raise ValueError("invalid document")
            return self
        except ValueError as exc:
            offset = self.tokens[min(self.i, len(self.tokens)-1)].start() if self.tokens else 0
            raise ValueError(f"expanded IDL line {self.source.count(chr(10),0,offset)+1}: {exc}") from exc
