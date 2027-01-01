# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Generate application calls against the same IDL used by the DDS vendors."""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent/"tools/codegen"))
from cpp_emitter import Cpp, escaped
from idl_model import Parser, sources
from xtypes_idlgen import replace

model = Parser(sources([here/"vendors/Telemetry.idl"], [])[0]).parse()
out = Path(sys.argv[1])
calls = ['#include "binding_samples.hpp"', '#include "AccessTypes.hpp"',
         '#ifdef XTYPES_VENDOR_RUN', '#include "Telemetry.h"', '#endif',
         'void access_bench::generated_access(){']
for name in sys.argv[2:]:
    record = model.declarations["Bench::"+name]
    fields = model.members(record)
    if not fields or any(m.type.kind not in ("long","int32") for m in fields):
        raise ValueError("expected int32 record: "+name)
    for vendor, prefix, api in [(False,"Bench::","xtypes_generated"),(True,"Bench_","cyclone_idlc")]:
        if vendor:
            calls.append("#ifdef XTYPES_VENDOR_RUN")
        calls.extend([f"{{ {prefix}{name} data{{}};",
                      f'record("{name}","{api}",data,{len(fields)},'])
        for read in (False,True):
            calls.append("[](const auto& s,Row& r){" if read else "[](auto& s,const Row& r){")
            for i,member in enumerate(fields):
                field = "s."+(member.name if vendor else escaped(member.name))
                calls.append(f"r[{i}]={field};" if read else f"{field}=r[{i}];")
            calls.append("}); }" if read else "},")
        if vendor:
            calls.append("#endif")
calls.append("}")
replace(out/"AccessTypes.hpp",Cpp(model, False, False, False).render())
replace(out/"binding_calls.cpp","\n".join(calls)+"\n")
