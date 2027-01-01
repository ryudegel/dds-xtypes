# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Traditional and Modern C++17 emitters share one resolved IDL model."""
import hashlib
import json
from copy import copy, deepcopy
from dataclasses import replace
from idl_model import CPP, PRIMITIVES, Type


WIRE_WIDTHS = {"boolean":1, "octet":1, "char":1, "short":2, "unsigned short":2,
          "long":4, "unsigned long":4, "long long":8, "unsigned long long":8,
          "float":4, "double":8}
for bits in (8,16,32,64):
    for prefix in ("int","uint"):
        WIRE_WIDTHS[prefix+str(bits)] = bits//8


def escaped(name):
    return "::".join("_cxx_" + part if part in CPP else part for part in name.split("::"))


def cpp_model(source):
    # Only the C++ spelling of declarations and constants changes. The parser's
    # token stream, XML events and resolution tables are not emission scratch.
    model = copy(source)
    model.declarations = {}
    def mapped(t):
        if not isinstance(t, Type):
            return t
        kind = escaped(t.kind) if t.kind in source.declarations else t.kind
        return Type(kind, tuple(map(mapped, t.args)), t.bound)

    for decl in source.declarations.values():
        members = [replace(m, name=escaped(m.name), type=mapped(m.type),
                           annotations=deepcopy(m.annotations)) for m in decl.members]
        d = replace(decl, name=escaped(decl.name), base=escaped(decl.base),
                    annotations=deepcopy(decl.annotations), members=members,
                    target=mapped(decl.target), values={escaped(k):v for k,v in decl.values.items()})
        d.idl_name = decl.name
        model.declarations[d.name] = d
    model.constants = source.constants.copy()
    model.const_decls = {name:(mapped(t),raw) for name,(t,raw) in source.const_decls.items()}
    return model


class Cpp:
    def __init__(self, model, modern, wire, metadata):
        self.model, self.modern, self.wire, self.metadata = cpp_model(model), modern, wire, metadata
        self.complete = set()
        self.delimited_sizes = {}
        self.delimited_leaves = set()
        self.document = "source_" + hashlib.sha256(model.source.encode()).hexdigest()[:20]

    def types(self, t, projection=False):
        k, n = t.kind, t.bound
        if k in PRIMITIVES:
            cpp = PRIMITIVES[k]
            return cpp, f"::xtypes_gen::Scalar<{cpp}>"
        if k in ("string", "wstring"):
            wide = k == "wstring"
            return ("std::u16string" if wide else "std::string",
                    f"::xtypes_gen::Text<{str(wide).lower()},{n}>")
        if k in ("sequence", "array"):
            cpp, spec = self.types(t.args[0], projection)
            if k == "sequence":
                return f"std::vector<{cpp}>", f"::xtypes_gen::List<{spec},{n},false>"
            for dim in reversed(t.args[1:]):
                cpp = f"std::array<{cpp},{dim}>"
                spec = f"::xtypes_gen::List<{spec},{dim},true>"
            return cpp, spec
        if k == "map":
            key, ks = self.types(t.args[0])
            val, vs = self.types(t.args[1])
            return f"std::map<{key},{val}>", f"::xtypes_gen::Dictionary<{ks},{vs},{n}>"
        d = self.model.declarations[k]
        cpp = "::" + k
        if d.kind == "typedef":
            return cpp, self.types(d.target, projection)[1]
        if d.kind in ("enum", "bitmask"):
            bits = d.annotations.get("bit_bound", 32)
            params = "true" if d.kind=="bitmask" else "false," + ",".join(map(str,d.values.values()))
            return cpp, f"::xtypes_gen::Enum<{cpp},{bits},{params}>"
        if projection and d.kind == "struct":
            return cpp, f"::xtypes_gen::KeyRecord<{cpp}>"
        if k not in self.complete:
            return cpp, f"::xtypes_gen::Deferred<{cpp}>"
        return cpp, cpp+"::xt_schema"

    def member_type(self,m,projection=False):
        cpp,spec = self.types(m.type,projection)
        if m.annotations.get("external"):
            return f"std::shared_ptr<{cpp}>", f"::xtypes_gen::External<{spec}>"
        return cpp,spec

    def validate_key(self,t):
        if t.kind in PRIMITIVES or t.kind in ("string","wstring"):
            return
        if t.kind == "array":
            return self.validate_key(t.args[0])
        d = self.model.declarations.get(t.kind)
        if d and d.kind == "typedef":
            return self.validate_key(d.target)
        if d and d.kind in ("enum","bitmask"):
            return
        if d and d.kind == "struct" and d.name in self.complete:
            members = self.model.members(d)
            for m in [x for x in members if x.annotations.get("key")] or members:
                if m.annotations.get("optional") or m.annotations.get("external"):
                    raise ValueError("indirect or optional nested key")
                self.validate_key(m.type)
            return
        raise ValueError("unsupported key projection " + t.kind)

    def storage(self, m):
        return m.name + ("_" if self.modern else "")

    def field(self, d, m, projection=False):
        _, spec = self.member_type(m,projection)
        optional = str(bool(m.annotations.get("optional"))).lower()
        mu = str(bool(m.annotations.get("must_understand") or m.annotations.get("key"))).lower()
        return (f"::xtypes_gen::Field<{spec},&::{d.name}::{self.storage(m)},"
                f"{m.id}u,{optional},{mu}>{{}}")

    def support(self, d, name, schema):
        lines = [f"    static constexpr auto xt_ext = ::xtypes_gen::Ext::{d.ext.upper()};",
                 f"    using xt_schema = {schema};",
                 f"    using TypeSupport = ::xtypes_gen::TypeSupport<{name}>;",
                 f'    static constexpr const char* xt_name = "{d.idl_name}";']
        if self.metadata:
            lines.append(f"    static const char* xt_idl() {{ return ::xtypes_gen::{self.document}; }}")
        if d.kind == "union":
            if d.ext == "mutable":
                ids = ",".join(str(m.id)+"u" for m in d.members)
                flags = ",".join(str(bool(m.annotations.get("must_understand"))).lower() for m in d.members)
                lines.extend([f"    inline static constexpr std::uint32_t xt_ids[] = {{0,{ids}}};",
                              f"    inline static constexpr bool xt_mu[] = {{false,{flags}}};"])
            lines.append("    static constexpr bool xt_keyed = false;")
            return lines
        fields = [self.field(d,m) for m in d.members]
        keys = sorted([m for m in self.model.members(d) if m.annotations.get("key")],key=lambda m:m.id)
        if d.base and any(m.annotations.get("key") for m in d.members):
            raise ValueError("derived structure cannot add key fields")
        own = "std::make_tuple(" + ",\n            ".join(fields) + ")"
        if d.base:
            own = f"std::tuple_cat(::{d.base}::xt_fields(),{own})"
        lines.append(f"    static constexpr auto xt_fields() {{ return {own}; }}")
        lines.append(f"    static constexpr bool xt_keyed = {str(bool(keys)).lower()};")
        for m in keys:
            if m.annotations.get("external"):
                raise ValueError("external key unsupported")
            self.validate_key(m.type)
        projected = keys or sorted(self.model.members(d),key=lambda m:m.id)
        fields = []
        for m in projected:
            owner = d
            while owner.base and m not in owner.members:
                owner = self.model.declarations[owner.base]
            fields.append(self.field(owner,m,True))
        lines.append("    static constexpr auto xt_keys() { return std::make_tuple("+",".join(fields)+"); }")
        return lines

    @staticmethod
    def load_fixed(kind, dst, offset, width, *, may_overlap=False, source="src"):
        # Only called after the containing span and native byte order are known.
        # Copy individual scalars, never host record padding or an unchecked bool.
        if kind == "boolean":
            return [f"if({source}[{offset}]>1)return false;", f"{dst}={source}[{offset}]!=0;"]
        lines = [f"static_assert(sizeof({dst})=={width});"]
        if kind in ("float", "double"):
            lines.append(f"static_assert(std::numeric_limits<decltype({dst})>::is_iec559);")
        copy = "memmove" if may_overlap else "memcpy"
        lines.append(f"std::{copy}(&{dst},{source}+{offset},{width});")
        return lines

    def appendable_size(self, d, widths):
        # DHEADER ends on a four-byte boundary. XCDR2 caps alignment at four.
        # A known nested APPENDABLE starts with its own aligned DHEADER.
        offset = 0
        packed = []
        unpacked = []
        nested = False
        array_bytes = 0
        eligible = True
        for member in d.members:
            if member.annotations.get("optional") or member.annotations.get("external"):
                return []
            t = member.type
            while t.kind in self.model.declarations and self.model.declarations[t.kind].kind == "typedef":
                t = self.model.declarations[t.kind].target
            if t.kind in self.delimited_sizes:
                alignment, size = 4, 4 + self.delimited_sizes[t.kind]
            elif t.kind in widths:
                size = widths[t.kind]
                alignment = min(size, 4)
            elif t.kind == "array" and len(t.args) == 2 and t.args[0].kind in widths:
                width = widths[t.args[0].kind]
                alignment, size = min(width, 4), width * t.args[1]
            else:
                return []
            offset += (-offset) % alignment
            field = "this->" + self.storage(member)
            if t.kind in self.delimited_leaves:
                nested = True
                packed.append(f"if(!{field}.xt_pack_delimited(dst+{offset+4},{size}))return false;")
                unpacked.append(f"if(!::xtypes_gen::read_leaf_v2(src+{offset}, {size-4}, {field}, fixed_left))return false;")
            elif t.kind in widths:
                unpacked.extend(self.load_fixed(t.kind, field, offset, size))
                packed.append(f"if(!::xtypes_gen::VC::write_native_at(dst,capacity,{offset+4},{field}))return false;")
            elif t.kind == "array" and t.args[0].kind == "octet":
                unpacked.append(f"std::memcpy({field}.data(),src+{offset},{size});")
                array_bytes += size
                packed.append(f"std::memcpy(dst+{offset+4},{field}.data(),{size});")
            else:
                eligible = False
            offset += size
        if not 0 < offset <= 0xffffffff:
            return []
        self.delimited_sizes[d.name] = offset
        lines = [f"    static constexpr std::uint32_t xt_body_size_v2={offset}u;"]
        # An IDL type may itself have a generated helper's name.
        write_name = "xt_pack_children_v2" if nested else "xt_pack_delimited"
        read_name = "xt_read_children_v2" if nested else "xt_read_body_v2"
        if d.name.rsplit("::", 1)[-1] in (write_name, read_name):
            return lines
        # Bound stack use and preserve nested records' transaction guards.
        if eligible and offset <= 256 and offset % 4 == 0:
            # This plan applies only to a complete root and its direct leaves.
            # Noncanonical nested lengths require the general evolution reader.
            if not nested:
                self.delimited_leaves.add(d.name)
            lines += [f"    bool {write_name}(std::uint8_t* dst,std::size_t capacity) const noexcept {{",
                      "        if(capacity<4+xt_body_size_v2 || !::xtypes_gen::VC::write_native_at(dst,capacity,0,xt_body_size_v2))return false;"]
            lines += ["        " + line for line in packed]
            lines += ["        return true;", "    }"]
            lines += [f"    bool {read_name}(const std::uint8_t* src,std::size_t length,std::size_t& fixed_left) noexcept {{",
                      "        if(!src || length<xt_body_size_v2)return false;"]
            if array_bytes:
                lines += [f"        if(fixed_left<{array_bytes})return false;", f"        fixed_left-={array_bytes};"]
            else:
                lines.append("        (void)fixed_left;")
            lines += ["        " + line for line in unpacked]
            lines += ["        return true;", "    }"]
        return lines

    def packed_record(self, d):
        # Descending wire widths prove that alignment cannot insert gaps.
        # Keep the normal codec for variable, inherited or constrained fields.
        name = d.name.rsplit("::", 1)[-1]
        # A declaration with the class name denotes a constructor in C++.
        # Keep the user's spelling and fall back to the ordinary schema.
        if d.ext == "appendable" and name == "xt_body_size_v2":
            return []
        if d.base and d.ext == "appendable":
            # Never inherit the base record's DHEADER length.
            return ["    static constexpr std::uint32_t xt_body_size_v2=0;"]
        if d.base or d.ext not in ("final", "appendable") or not 1 <= len(d.members) <= 32:
            return []
        widths = WIRE_WIDTHS
        if d.ext == "appendable":
            return self.appendable_size(d, widths)
        if name in ("xt_pack", "xt_unpack", "xt_unpack_rows", "xt_packed_width", "xt_first_width"):
            return []
        first = previous = offset = 0
        writes = []
        reads = []
        rows = []
        # Snapshot both vector bounds for Traditional. Re-reading size and
        # data after each byte copy inhibited loop optimization (DCR-867).
        # Keep the Modern expansion stable until its field-input cost clears.
        if self.modern:
            target = "values[i]."
            loop = ["        for(std::size_t i=0;i<values.size();++i){",
                    "            const auto* src=data+i*stride;"]
        else:
            target = "row."
            loop = ["        std::size_t offset=0;",
                    "        for(auto& row:values){",
                    "            const auto* src=data+offset;",
                    "            offset+=stride;"]
        # Keep Traditional on unpack_at. Its field-input regression is tracked in DCR-894.
        for m in d.members:
            width = widths.get(m.type.kind)
            if (not width or (previous and previous < width) or
                    m.annotations.get("optional") or m.annotations.get("external")):
                return []
            first = first or width
            previous = width
            writes.append(f"::xtypes_gen::VC::write_native_at(dst,xt_packed_width,{offset},this->{self.storage(m)})")
            if self.modern:
                # The generated offsets are checked as a single span. Copy each
                # scalar separately, without assuming a native record layout.
                reads.extend(self.load_fixed(m.type.kind, "this->"+self.storage(m), offset, width,
                                             may_overlap=True))
            else:
                reads.append(f"::xtypes_gen::unpack_at(src,xt_packed_width,{offset},this->{self.storage(m)})")
            rows.extend(self.load_fixed(m.type.kind, target+self.storage(m), offset, width))
            offset += width
        # One span check for the whole sequence. Keep boolean domain
        # checks per row and avoid a separate call per floating-point field.
        # Keep Modern's existing writer. The new prefix path improved the
        # Traditional mapping, but affected Modern field input (DCR-864).
        prefix = (["    static constexpr bool xt_known_sequence_length=true;"]
                  if not self.modern and offset % 4 == 0 and name != "xt_known_sequence_length" else [])
        if self.modern:
            unpack = ["        if(!src || capacity<xt_packed_width)return false;",
                      "        " + "\n        ".join(reads),
                      "        return true;"]
        else:
            unpack = ["        if(capacity<xt_packed_width)return false;",
                      "        return " + " &&\n            ".join(reads) + ";"]
        return prefix + [f"    static constexpr std::size_t xt_packed_width={offset};",
                f"    static constexpr std::size_t xt_first_width={first};",
                "    bool xt_pack(std::uint8_t* dst,std::size_t capacity) const noexcept {",
                "        if(capacity<xt_packed_width)return false;",
                "        return " + " &&\n            ".join(writes) + ";", "    }",
                "    bool xt_unpack(const std::uint8_t* src,std::size_t capacity) noexcept {",
                *unpack, "    }",
                f"    static bool xt_unpack_rows(const std::uint8_t* data,std::size_t size,std::size_t stride,std::vector<::{d.name}>& values) noexcept {{",
                "        if(values.empty())return true;",
                "        if(!data || stride<xt_packed_width || size<xt_packed_width ||",
                "           values.size()-1>(size-xt_packed_width)/stride)return false;",
                *loop,
                "            " + "\n            ".join(rows),
                "        }",
                "        return true;",
                "    }"]

    def dense_integer(self, d):
        # Exact-width integers only. The C++ trait also checks ownership,
        # trivial copying, standard layout and both kinds of padding.
        if (d.base or d.ext != "final" or not d.members or
                d.name.rsplit("::", 1)[-1].startswith("xt_dense_")):
            return []
        k = d.members[0].type.kind
        if (k not in WIRE_WIDTHS or k in ("boolean", "float", "double", "char") or
                any(m.type.kind != k or m.annotations.get("optional") or
                    m.annotations.get("external") for m in d.members)):
            return []
        return [f"    using xt_dense_owner = ::{d.name};",
                f"    using xt_dense_scalar = {PRIMITIVES[k]};",
                f"    static constexpr std::size_t xt_dense_count = {len(d.members)};",
                f"    static constexpr std::size_t xt_dense_width = {WIRE_WIDTHS[k]};"]

    def grouped_write(self, d):
        # Equal-width consecutive scalars have the alignment of a CDR array.
        # Keep optional, external, nested and variable fields on the normal path.
        if d.base or d.ext != "final":
            return []
        def width(m):
            if m.annotations.get("optional") or m.annotations.get("external"):
                return None
            return WIRE_WIDTHS.get(m.type.kind)

        if d.name.rsplit("::", 1)[-1] in (
                "xt_write_owner", "xt_write_fields", "xt_text_tail_owner", "xt_prefix_owner",
                "xt_prefix_max", "xt_pack_prefix", "xt_read_prefix", "xt_tail_fields"):
            return []
        markers = []
        fields = []
        i = 0
        while i < len(d.members):
            w = width(d.members[i])
            end = i+1
            while (w and end < len(d.members) and (end-i+1)*w <= 256
                   and width(d.members[end]) == w):
                end += 1
            # After variable text, the first scalar determines padding
            # at run time. A required homogeneous-width tail pays it once.
            text_tail = (i > 0 and d.members[i-1].type.kind in ("string", "wstring")
                         and end == len(d.members) and end-i > 1)
            if text_tail and i == 1 and w == 4:
                markers.append(f"    using xt_text_tail_owner = ::{d.name};")
            if end-i < 8 and not text_tail:
                fields.extend(self.field(d,m) for m in d.members[i:end])
            else:
                ptrs = ",".join(f"&::{d.name}::{self.storage(m)}" for m in d.members[i:end])
                fields.append(f"::xtypes_gen::ScalarRun<{w},{ptrs}>{{}}")
            i = end
        if len(fields) == len(d.members):
            # A reusable root starts at CDR offset zero. Fold the scalar
            # prefix up to the first variable, nested, or indirect member.
            # Do not reuse these offsets for a nested record.
            if len(d.members) > 32:
                return []
            prefix = []
            loads = []
            sizes = [0, 0]
            for m in d.members:
                w = width(m)
                if not w:
                    break
                offsets = [n + (-n) % min(w, cap) for n, cap in zip(sizes, (8, 4))]
                sizes = [n+w for n in offsets]
                pos = str(offsets[0]) if offsets[0] == offsets[1] else f"(xt_v2?{offsets[1]}:{offsets[0]})"
                loads.extend(self.load_fixed(m.type.kind, "this->"+self.storage(m), pos, w, source="xt_src"))
                prefix.append(f"::xtypes_gen::VC::write_native_at(xt_dst,xt_capacity,{pos},this->{self.storage(m)})")
            if len(prefix) < 2:
                return []
            # Group consecutive required fixed arrays of equal wire width.
            # The first array determines alignment at the actual cursor.
            def element(m):
                t = m.type
                if (t.kind != "array" or len(t.args) != 2 or t.args[0].kind == "boolean"
                        or m.annotations.get("optional") or m.annotations.get("external")):
                    return None
                return WIRE_WIDTHS.get(t.args[0].kind)

            i = len(prefix)
            rest = []
            while i < len(fields):
                w = element(d.members[i])
                end, size = i, 0
                while w and end < len(fields) and element(d.members[end]) == w:
                    size += d.members[end].type.args[1] * w
                    if size > 256:
                        break
                    end += 1
                if end < i+2:
                    rest.append(fields[i])
                    i += 1
                else:
                    ptrs = ",".join(f"&::{d.name}::{self.storage(m)}" for m in d.members[i:end])
                    rest.append(f"::xtypes_gen::ArrayRun<{w},{ptrs}>{{}}")
                    i = end
            tail = ",\n            ".join(rest)
            read_prefix = [
                "    bool xt_read_prefix(::xtypes_gen::Buffer& xt_buffer) noexcept {",
                "        const bool xt_v2=xt_buffer.version()==::xtypes_gen::Version::XCDR2;",
                f"        const std::size_t xt_size=xt_v2?{sizes[1]}:{sizes[0]};",
                "        if(xt_buffer.position()!=0 || xt_buffer.remaining()<xt_size)return false;",
                "        const auto* xt_src=xt_buffer.input_data();",
                *["        "+line for line in loads],
                "        return xt_buffer.seek(xt_size);",
                "    }"]
            return [f"    using xt_prefix_owner = ::{d.name};",
                    f"    static constexpr std::size_t xt_prefix_max={max(sizes)};",
                    "    std::size_t xt_pack_prefix(std::uint8_t* xt_dst,std::size_t xt_capacity,bool xt_v2) const noexcept {",
                    "        if(!(" + " && ".join(prefix) + "))return 0;",
                    f"        return xt_v2?{sizes[1]}:{sizes[0]};",
                    "    }",
                    *read_prefix,
                    f"    static constexpr auto xt_tail_fields() {{ return std::make_tuple({tail}); }}"]
        return markers + [f"    using xt_write_owner = ::{d.name};",
                "    static constexpr auto xt_write_fields() { return std::make_tuple(" +
                ",\n            ".join(fields) + "); }"]

    def structure(self, d, name):
        suffix = f" : public ::{d.base}" if d.base else ""
        lines = [f"struct {name}{suffix} {{"]
        methods = []
        if self.modern:
            lines.append("private:")
            for child in self.model.declarations.values():
                parent = child.base
                while parent:
                    if parent == d.name:
                        lines.append(f"    friend ::{child.name};")
                        break
                    parent = self.model.declarations[parent].base
        names = {m.name for m in self.model.members(d)}
        for m in d.members:
            if (m.name in (name,"TypeSupport") or m.name.startswith("xt_") or
                    (self.modern and (m.name+"_" in names or m.name.endswith("_")))):
                raise ValueError(f"reserved generated field {m.name}")
            cpp, _ = self.member_type(m)
            if m.annotations.get("optional"):
                cpp = f"std::optional<{cpp}>"
            var = self.storage(m)
            initial = ""
            decl = self.model.declarations.get(m.type.kind)
            while decl and decl.kind=="typedef":
                decl = self.model.declarations.get(decl.target.kind)
            if decl and decl.kind == "enum" and not (m.annotations.get("optional") or m.annotations.get("external")):
                initial = cpp+"::"+next(iter(decl.values))
            lines.append(f"    {cpp} {var}{{{initial}}};")
            if self.modern:
                scalar = m.type.kind in PRIMITIVES and not (m.annotations.get("optional") or m.annotations.get("external"))
                arg = cpp if scalar else "const "+cpp+"&"
                methods.extend([f"    {arg} {m.name}() const noexcept {{ return {var}; }}",
                                f"    {cpp}& {m.name}() noexcept {{ return {var}; }}",
                                f"    void {m.name}({arg} v) {{ {var} = v; }}"])
                if not scalar:
                    methods.append(f"    void {m.name}({cpp}&& v) {{ {var} = std::move(v); }}")
                if cpp == "std::string":
                    # 실제 C 문자열에만 직접 대입한다. std::string의 내장 NUL,
                    # 기존 복사·이동 오버로드 및 사용자 정의 변환을 구분한다.
                    methods.extend([
                        f"    template<std::size_t xt_n> void {m.name}(const char (&v)[xt_n]) {{",
                        "        const auto* xt_end=std::char_traits<char>::find(v,xt_n,char{});",
                        '        if(!xt_end) throw std::invalid_argument("unterminated array");',
                        "        const auto xt_len=static_cast<std::size_t>(xt_end-v);",
                        f"        if({var}.size()==xt_len) std::char_traits<char>::move({var}.data(),v,xt_len);",
                        f"        else {var}=std::string(v,xt_len);",
                        "    }"])
        if self.modern:
            lines.extend(["public:"]+methods)
        if self.wire:
            lines.extend(self.support(d,name,f"::xtypes_gen::Record<{name}>"))
            lines.extend(self.dense_integer(d))
            lines.extend(self.packed_record(d) or self.grouped_write(d))
        return lines+["};"]

    def union(self, d, name):
        disc, ds = self.types(d.target)
        branches = [self.member_type(m) for m in d.members]
        cases, default = [], 0
        for i,m in enumerate(d.members,1):
            for label in m.cases:
                if label is None:
                    default = i
                else:
                    cases.append(f"        case {label}: return {i};")
        # 판별자 초기값과 variant 활성 분기를 함께 결정한다. 별칭도 추적한다.
        enum = self.model.declarations.get(d.target.kind)
        while enum and enum.kind == "typedef":
            enum = self.model.declarations.get(enum.target.kind)
        initial_disc, initial_data = "", ""
        initial_value = 0
        if enum and enum.kind == "enum":
            first,initial_value = next(iter(enum.values.items()))
            initial_disc = f"{disc}::{first}"
        index = next((i for i,m in enumerate(d.members,1) if initial_value in m.cases),default)
        if index:
            initial_data = f"std::in_place_index<{index}>"
        lines = [f"struct {name} {{", f"    using discriminator_type = {disc};",
                 f"    discriminator_type discriminator{{{initial_disc}}};",
                 "    std::variant<std::monostate,"+",".join(t for t,_ in branches)+"> data{"+initial_data+"};",
                 "    static constexpr std::size_t xt_select(discriminator_type d) {",
                 "        switch(static_cast<std::int64_t>(d)) {", *cases,
                 f"        default: return {default};", "        }", "    }"]
        for i,(m,(cpp,_)) in enumerate(zip(d.members,branches),1):
            lines.extend([f"    const {cpp}& {m.name}() const {{ return std::get<{i}>(data); }}",
                          f"    void {m.name}(discriminator_type d, {cpp} v) {{",
                          f'        if(xt_select(d)!={i}) throw std::invalid_argument("inactive branch");',
                          f"        data.emplace<{i}>(std::move(v)); discriminator=d;", "    }"])
        if self.wire:
            spec = f"::xtypes_gen::Choice<{name},{ds},"+",".join(s for _,s in branches)+">"
            lines.extend(self.support(d,name,spec))
        return lines+["};"]

    def definition(self,d):
        scope, _, name = d.name.rpartition("::")
        if d.kind == "struct":
            body = self.structure(d,name)
        elif d.kind == "union":
            body = self.union(d,name)
        elif d.kind == "typedef":
            body = [f"using {name} = {self.types(d.target)[0]};"]
        else:
            flags = d.kind == "bitmask"
            underlying = "std::uint64_t" if flags else "std::int32_t"
            body = [f"enum class {name} : {underlying} {{"]
            for key, val in d.values.items():
                value = f"1ULL << {val}" if flags else str(val)
                body.append(f"    {key} = {value},")
            body.append("};")
            if flags:
                for op in ("|","&","^"):
                    body.append(f"constexpr {name} operator{op}({name} x,{name} y) noexcept {{"
                                f" return static_cast<{name}>(static_cast<{underlying}>(x){op}static_cast<{underlying}>(y)); }}")
        if scope:
            body = [f"namespace {scope} {{"]+body+["}"]
        return body

    def render(self):
        lines = ["#pragma once", "// Generated from IDL. Regenerate to update."]
        for h in "array cstdint cstddef map memory optional stdexcept string tuple utility variant vector".split():
            lines.append(f"#include <{h}>")
        if self.wire:
            lines.append('#include "xtypes_generated.hpp"')
        if self.metadata:
            lines += ['#include "xtypes_metadata.hpp"', "namespace xtypes_gen {",
                      f"inline constexpr char {self.document}[] ="]
            lines += [json.dumps(x,ensure_ascii=False) for x in self.model.source.splitlines(True)]
            lines += [";", "}"]
        for d in self.model.declarations.values():
            if d.kind in ("struct", "union"):
                scope, _, name = d.name.rpartition("::")
                lines.append(f"namespace {scope} {{ struct {name}; }}" if scope else f"struct {name};")
        def check(t, indirect=False):
            if not isinstance(t,Type):
                return
            target = self.model.declarations.get(t.kind)
            if target and target.kind == "typedef":
                check(target.target, indirect)
            elif target and not indirect and t.kind not in self.complete:
                raise ValueError("incomplete by-value type " + t.kind)
            for arg in t.args:
                check(arg, indirect or t.kind == "sequence")
        for d in self.model.declarations.values():
            check(d.target)
            for m in d.members:
                check(m.type, bool(m.annotations.get("external")))
            lines += [""] + self.definition(d)
            self.complete.add(d.name)
        # 열거 리터럴의 조회용 별칭을 중복 생성하지 않는다.
        for full,(typ,_) in self.model.const_decls.items():
            scope,_,name = escaped(full).rpartition("::")
            value = self.model.constants[full]
            cpp = self.types(typ)[0]
            if isinstance(value,str):
                # typedef를 포함한 문자열 매핑을 유지한다.
                decl = f"inline const {cpp} {name} = {json.dumps(value,ensure_ascii=False)};"
            else:
                literal = json.dumps(value)
                if type(value) is int:
                    if value == -(1<<63):
                        literal = "(-9223372036854775807LL-1)"
                    elif value > (1<<63)-1:
                        literal += "ULL"
                if type(value) is float or typ.kind in self.model.declarations:
                    literal = f"static_cast<{cpp}>({literal})"
                decl = f"inline constexpr {cpp} {name} = {literal};"
            lines.append(f"namespace {scope} {{ {decl} }}" if scope else decl)
        return "\n".join(lines)+"\n"
