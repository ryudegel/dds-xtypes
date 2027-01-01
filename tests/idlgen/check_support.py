# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise the static support generator with only the Python standard library."""
from pathlib import Path
import sys
import tempfile

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1]/"tools/codegen"))
from idl_model import Parser, sources
from support_emitter import GenerationPlan, Profile, Support


def reject(action):
    try:
        action()
    except ValueError:
        return
    raise AssertionError("invalid generation request succeeded")


model = Parser(sources([here/"StaticFixture.idl"], [])[0]).parse()
profile = Profile("XCDR2","LITTLE",64)
requests = [("Leaf","Leaf",True,profile,"fixture")]
identity = {"Leaf":(bytes(range(14)),bytes(range(14,28)))}
plan = GenerationPlan.compile(model, requests, registrations=identity, separate=True, manifest=True)
header, metadata, manifest = plan.files
assert "GeneratedSupport<" in header[1] and "get_value()" in header[1]
assert "Registration_Leaf" not in header[1]
assert metadata[0]=="Registration_Leaf.hpp" and "complete[14]" in metadata[1]
assert "minimal[14]" in metadata[1] and "Registration_Leaf.hpp\t" in manifest[1]
assert "Registration_Leaf" in GenerationPlan.compile(model,requests,registrations=identity).files[0][1]
reject(lambda: GenerationPlan.compile(model,requests,registrations={"Leaf":(b"",bytes(14))}))
reject(lambda: GenerationPlan.compile(model,requests,max_bytes=len(header[1].encode())-1))
reject(lambda: GenerationPlan.compile(model,requests,registrations=identity,separate=True,max_files=1))
reject(lambda: GenerationPlan.compile(model,requests,registrations=identity,separate=True,max_path=20))
reject(lambda: GenerationPlan.compile(model,requests+[("leaf","Leaf",False,profile,"fixture")]))
reject(lambda: GenerationPlan.compile(model,[]))
reject(lambda: Profile("XCDR2","LITTLE",0))
reject(lambda: Support(model,False,Profile("XCDR1","LITTLE",64)).render("Pair"))
for invalid in ("../outside","a::class","a::::b","x__y"):
    reject(lambda: Support(model,False).render("Leaf",invalid))
array = Support(model,False,profile).render("Pair")
assert "PrimitiveArrayXcdr2<std::int32_t>" in array and "max_bytes!=64ull" in array
raw = Support(model,True,profile).render("Octets")
assert "PrimitiveSequenceXcdr2<std::byte>" in raw and "element_limit=8ull" in raw
assert "NativeData" not in raw and "SerializationIR" not in raw
union = Support(model,True,profile).render("Choice")
assert "case 18446744073709551615ull: return 7u;" in union and "default: return 9u;" in union
assert "GeneratedUnion<" in union and "StaticStructField<7," in union
envelope = Parser("""module Events {
    @final struct Event { @id(7) boolean flag; @key @id(2) long value; };
    @final struct Envelope { @id(1) Event event; @id(2) long ids[2]; };
};""").parse()
nested = Support(envelope,True).render("Events::Envelope","fleet")
assert "namespace fleet::Events::modern" in nested and "StaticKeyField<2," in nested
assert "StaticArrayField<2," in nested and "Child_1::field_flag" in nested
model.declarations.clear()
with tempfile.TemporaryDirectory() as tmp:
    plan.emit(Path(tmp))
    for path, content in plan.files:
        assert (Path(tmp)/path).read_text()==content
print("Python static support, metadata, profiles and frozen output checks passed")
