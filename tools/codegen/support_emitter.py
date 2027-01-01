# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Python emitter for the original static-only wire support interfaces."""
import re
from dataclasses import dataclass
from idl_model import CPP
from idl_model import PRIMITIVES
from cpp_emitter import escaped

NS = "dds::xtypes::detail::"


@dataclass(frozen=True)
class Profile:
    version: str
    endian: str
    limit: int

    def __post_init__(self):
        if self.version not in ("XCDR1", "XCDR2") or self.endian not in ("BIG", "LITTLE") or not 0 < self.limit <= 0xffffffff:
            raise ValueError("invalid wire profile")

    def policy(self):
        return (f"{NS}GeneratedWire<dds::cdr::CdrVersion::{self.version},"
                f"dds::cdr::Endianness::{self.endian},{self.limit}ull>")


class Support:
    def __init__(self, model, modern, profile=None):
        self.model = model
        self.modern = modern
        self.profile = profile
        self.remaining = 4096

    def resolve(self, t):
        while t.kind in self.model.declarations and self.model.declarations[t.kind].kind == "typedef":
            t = self.model.declarations[t.kind].target
        return t

    def scalar(self, t):
        kind = self.resolve(t).kind
        if kind not in PRIMITIVES or kind == "wchar":
            raise ValueError("unsupported static support field " + kind)
        return PRIMITIVES[kind]

    def collection(self, t, scope, name):
        if self.profile and self.profile.version != "XCDR2":
            raise ValueError("standalone primitive collections require XCDR2")
        if t.kind == "array" and len(t.args) == 2:
            count, codec = t.args[1], "PrimitiveArrayXcdr2"
        elif t.kind == "sequence" and t.bound:
            count, codec = t.bound, "PrimitiveSequenceXcdr2"
        else:
            raise ValueError("bounded primitive collection required")
        item = self.resolve(t.args[0])
        cpp = {"octet":"std::byte","uint8":"std::byte","boolean":"std::uint8_t"}.get(item.kind)
        if not cpp:
            cpp = self.scalar(item)
        lines = [f"#include <dds/xtypes/wire/{codec}.hpp>", "#include <stdexcept>",
                 f"namespace {scope} {{", f"struct {name} final {{"]
        if self.profile:
            lines.append("private:")
        lines.extend([f"    using Codec={NS}{codec}<{cpp}>;", "public:",
                      f"    static constexpr std::size_t element_limit={count}ull;",
                      "    static Codec codec(dds::cdr::Endianness endian,std::size_t max_bytes) {"])
        if self.profile:
            lines.append(f"        if(endian!=dds::cdr::Endianness::{self.profile.endian} || "
                         f'max_bytes!={self.profile.limit}ull)throw std::invalid_argument("generated profile mismatch");')
        return lines + ["        return Codec(endian,element_limit,max_bytes);", "    }", "};", "}"]

    def record(self, d, name, level=0, parent=""):
        owner = parent + name
        if level >= 64 or d.ext != "final" or d.kind not in ("struct", "union"):
            raise ValueError("static support requires a finite FINAL record")
        union = d.kind == "union"
        lines = [f"struct {name} final {{"]
        fields, manifest = [], []
        if union:
            disc = self.scalar(d.target)
            lines.append(f"    {disc} discriminator{{}};")
        members = self.model.members(d)
        for m in members:
            self.remaining -= 1
            if self.remaining < 0:
                raise ValueError("static support member limit")
            t = self.resolve(m.type)
            key, optional = bool(m.annotations.get("key")), bool(m.annotations.get("optional"))
            must = m.annotations.get("must_understand")
            if m.annotations.get("external") or (union and must):
                raise ValueError("unsupported static field policy")
            child = self.model.declarations.get(t.kind)
            extra = ""
            if child or t.kind == "array":
                if optional or (must and not key):
                    raise ValueError("unsupported composite field policy")
                if child and child.kind == "struct":
                    cpp = f"Child_{m.id}" + (f"_{level}" if level else "")
                    nested, descriptors = self.record(child,cpp,level+1,owner+"::")
                    lines.extend("    "+line for line in nested)
                    extra = "," + ",".join(descriptors)
                    tag = "StaticKeyStructField" if key else "StaticStructField"
                elif t.kind == "array" and len(t.args)==2 and t.args[1]<=1048576:
                    cpp = f"std::array<{self.scalar(t.args[0])},{t.args[1]}>"
                    tag = "StaticKeyArrayField" if key else "StaticArrayField"
                else:
                    raise ValueError("unsupported composite field " + t.kind)
            else:
                cpp = self.scalar(t)
                if optional:
                    cpp = f"std::optional<{cpp}>"
                tag = "StaticKeyField" if key else "StaticMustUnderstandField" if must else "StaticField"
            field = "field_"+m.name
            lines.append(f"    {cpp} {field}{{}};")
            if self.modern:
                lines.append(f"    const {cpp}& get_{m.name}() const noexcept {{return {field};}}")
                lines.append(f"    void set_{m.name}({cpp} v) noexcept {{{field}=v;}}")
            fields.append(f"{NS}{tag}<{m.id},&{owner}::{field}{extra}>")
            manifest.append(f'{{{m.id},"{m.name}",{str(key).lower()},{str(optional).lower()}}}')
        if union:
            fallback = "std::nullopt"
            lines.extend(["    struct Selector {", "        static constexpr bool discriminator_key=false;",
                          f"        static constexpr std::optional<std::uint32_t> select({disc} d) noexcept {{",
                          "            switch(static_cast<std::uint64_t>(d)){"])
            for m in members:
                for label in m.cases:
                    if label is None:
                        fallback = f"{m.id}u"
                    else:
                        lines.append(f"            case {label % (1<<64)}ull: return {m.id}u;")
            lines.extend([f"            default: return {fallback};", "            }", "        }",
                          "        static constexpr bool reachable(std::uint32_t id) noexcept {",
                          "            return "+" || ".join(f"id=={m.id}u" for m in members)+";",
                          "        }", "    };"])
            codec = f"{NS}StaticUnionCodec<{name},&{name}::discriminator,Selector,"+",".join(fields)+">"
            if self.profile:
                codec = f"{NS}GeneratedUnion<{name},{codec},{self.profile.policy()}>"
            lines.append(f"    using Codec={codec};")
        else:
            if not level:
                support = f"{NS}StaticTypeSupport<{name},"+",".join(fields)+">"
                if self.profile:
                    support = f"{NS}GeneratedSupport<{support},{self.profile.policy()}>"
                lines.append(f"    using Support={support};")
            lines.extend(["    struct Member {std::uint32_t id;const char* name;bool key;bool optional;};",
                          f"    inline static constexpr std::array<Member,{len(members)}> members{{{{"
                          + ",".join(manifest)+"}};"])
        return lines+["};"], fields

    def render(self, root, prefix="generated", stem=None, declared=True):
        self.remaining = 4096
        for ident in prefix.split("::") + ([stem] if stem is not None else []):
            if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*",ident) or "__" in ident or ident in CPP:
                raise ValueError("invalid support identifier " + ident)
        d = self.model.declarations.get(root)
        if not d:
            raise ValueError("unknown support root " + root)
        scope, _, short = root.rpartition("::")
        name = "Type_" + (stem or short)
        namespace = prefix + ("::"+escaped(scope) if scope and declared else "")
        lines = ["#pragma once", "#include <cstddef>", "#include <cstdint>"]
        if d.kind == "typedef":
            lines.extend(self.collection(self.resolve(d.target),namespace,name))
        else:
            mode = "modern" if self.modern else "traditional"
            body, _ = self.record(d,name)
            lines.extend(["#include <dds/xtypes/wire/StaticTypeSupport.hpp>", "#include <array>",
                          "#include <optional>", f"namespace {namespace}::{mode} {{", *body, "}"])
        output = "\n".join(lines)+"\n"
        if len(output.encode()) > 4*1024*1024:
            raise ValueError("support header exceeds 4 MiB")
        return output


@dataclass(frozen=True)
class GenerationPlan:
    """Immutable output snapshot. Validate a bundle before replacing files."""
    files: tuple

    @classmethod
    def compile(cls, model, requests, *, max_files=256, max_bytes=4194304, max_path=128,
                manifest=False, registrations=None, separate=False):
        outputs = []
        names = set()
        registrations = registrations or {}

        def add(name, body):
            if len(name.encode()) > max_path or name.casefold() in names:
                raise ValueError("invalid or duplicate output path")
            if len(outputs) >= max_files or sum(len(x.encode()) for _,x in outputs)+len(body.encode()) > max_bytes:
                raise ValueError("output limit exceeded")
            names.add(name.casefold())
            outputs.append((name,body))

        if not requests:
            raise ValueError("empty generation plan")
        for stem, root, modern, policy, prefix in requests:
            body = Support(model,modern,policy).render(root,prefix,stem)
            metadata = ""
            if stem in registrations:
                # Identifiers must come from an external, validated registration.
                # This exporter does not compute TypeObject identities.
                complete, minimal = registrations[stem]
                metadata = f"namespace {prefix} {{\nstruct Registration_{stem} final {{\n"
                for key, value in (("complete",complete),("minimal",minimal)):
                    if not isinstance(value,bytes) or len(value)!=14:
                        raise ValueError("expected a 14-byte equivalence hash")
                    data = ",".join(f"0x{x:02x}" for x in value)
                    metadata += f"    inline static constexpr std::uint8_t {key}[14]={{{data}}};\n"
                metadata += "};\n}\n"
            add("Type_"+stem+".hpp",body+("" if separate else metadata))
            if metadata and separate:
                add("Registration_"+stem+".hpp","#pragma once\n#include <cstdint>\n"+metadata)
        if set(registrations)-{request[0] for request in requests}:
            raise ValueError("registration without a target")
        if manifest:
            add("manifest.tsv","".join(f"{path}\t{len(body.encode())}\n" for path,body in outputs))
        return cls(tuple(outputs))

    def emit(self, directory):
        from xtypes_idlgen import replace
        for name, body in self.files:
            replace(directory/name,body)
