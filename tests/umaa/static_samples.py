# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Emit ordinary C++ field assignments for the two DCR-809 UMAA samples."""
from cpp_emitter import escaped
from idl_model import PRIMITIVES, Parser, sources

VALUES = {
    "bool":"true", "char":"'A'", "char16_t":"u'B'", "float":"1.25f", "double":"2.5",
    "std::int8_t":"7", "std::uint8_t":"8", "std::int16_t":"9", "std::uint16_t":"10",
    "std::int32_t":"11", "std::uint32_t":"12", "std::int64_t":"13", "std::uint64_t":"14",
}


def emit_samples(paths, root, modern):
    source, _ = sources(paths, [root])
    model = Parser(source).parse()
    structs = [d for d in model.declarations.values() if d.kind in ("struct","union")]
    def signature(d):
        return f"void populate(::{escaped(d.name)}& x,bool full,unsigned seed)"
    lines = ['#include "model.hpp"'] + [signature(d)+";" for d in structs]

    def assign(t, target, seed, level=0):
        kind = t.kind
        if kind == "octet":
            value = f"static_cast<std::uint8_t>(({seed})%251u+1u)"
        elif kind in PRIMITIVES:
            value = VALUES[PRIMITIVES[kind]]
        elif kind == "string":
            length = t.bound if 0<t.bound<=65536 else 1
            value = f"std::string(full?{length}u:1u,'U')"
        elif kind == "wstring":
            value = 'u"W"'
        elif kind in ("array","sequence"):
            if kind=="sequence":
                lines.append(f"    {target}.resize(full?1u:0u);")
            elif len(t.args)!=2:
                raise ValueError("expected one-dimensional UMAA array")
            index = f"i{level}"
            lines.append(f"    for(unsigned {index}=0;{index}<{target}.size();++{index}){{")
            assign(t.args[0],f"{target}[{index}]",f"({seed})*31u+{index}",level+1)
            lines.append("    }")
            return
        else:
            d = model.declarations[kind]
            if d.kind=="typedef":
                return assign(d.target,target,seed,level)
            if d.kind!="enum":
                lines.append(f"    populate({target},full,{seed});")
                return
            enum = "::"+escaped(kind)+"::"
            value = f"full ? {enum}{escaped(next(reversed(d.values)))} : {enum}{escaped(next(iter(d.values)))}"
        lines.append(f"    {target} = {value};")

    for d in structs:
        lines.append(signature(d)+" {")
        if d.kind=="union":
            # The dynamic IDL parser uses SeparateDiscriminator, so UMAA
            # sequential branch IDs begin at zero, independent of variant index.
            for full,i in ((False,0),(True,len(d.members)-1)):
                member = d.members[i]
                label, = member.cases
                lines.append("    if(!full) {" if not full else "    else {")
                lines.append(f"        ::{escaped(member.type.kind)} branch{{}};")
                assign(member.type,"branch",f"seed*31u+{i}u")
                lines.append(f"        x.{escaped(member.name)}(static_cast<::{escaped(d.target.kind)}>({label}),std::move(branch));")
                lines.append("    }")
        else:
            for m in model.members(d):
                target = "x."+escaped(m.name)+("()" if modern else "")
                if m.annotations.get("optional"):
                    lines.append("    if(full){")
                    lines.append(f"        {target}.emplace();")
                    target += ".value()"
                assign(m.type,target,f"seed*31u+{m.id}u")
                if m.annotations.get("optional"):
                    lines.append("    }")
        lines.append("}")
    return "\n".join(lines)+"\n"
