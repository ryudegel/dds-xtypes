# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""고정된 UMAA 자료에서 공통 성능 시험에 필요한 선언만 뽑는다."""
from pathlib import Path
import hashlib
import re
import sys

sys.path.insert(0,str(Path("tools/codegen").resolve()))
from idl_model import Parser, sources

root=Path("_umaa")
topics=[
    "UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType",
    "UMAA::SA::DateTimeStatus::DateTimeReportType",
    "UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType",
    "UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType",
]
paths=[]
for topic in topics:
    path,=root.rglob(topic.split("::")[-1]+".idl")
    paths.append(path)
text,dependencies=sources(paths,[root])
model=Parser(text).parse()
emitted=set()
# Normalize the pinned OMG comment annotations with the same code as
# the full 625-pair regression. Keep the four independent FINAL shapes
# in the benchmark namespace for all generators and runtime type builders.
sys.path.insert(0,str(Path("tests/interop").resolve()))
from prepare_shapes import normalized_idl, read_blob
shapes=normalized_idl(read_blob(Path("_shapes"),"ShapeType.idl").decode())
definitions=re.findall(r"@final struct Shape[1-4]Final [^}]+};",shapes)
if len(definitions)!=4:
    raise ValueError("unexpected OMG ShapeType.idl")
lines=["module Bench {",shapes.split(";",1)[0]+";",*definitions,
       "@final struct SparseReadings { @id(2) long v1; @id(19) long v2; @id(113) long v3; @id(501) long v4; };",
       "@final struct OffsetReadings { @id(41) long v1; @id(42) long v2; @id(43) long v3; @id(44) long v4; };",
       "};"]

def emit(name):
    if name in emitted:
        return
    decl=model.declarations[name]
    if decl.kind!="struct" or decl.base or decl.ext!="appendable" or set(decl.annotations)-{"nested","appendable"}:
        raise ValueError(name)
    fields=[]
    for i,m in enumerate(decl.members):
        if m.id!=i or set(m.annotations)-{"key"}:
            raise ValueError(m.name)
        typ=m.type
        while typ.kind in model.declarations and model.declarations[typ.kind].kind=="typedef":
            typ=model.declarations[typ.kind].target
        suffix=""
        if typ.kind=="array":
            suffix="".join(f"[{dim}]" for dim in typ.args[1:])
            typ=typ.args[0]
        if typ.kind not in ("long","long long","octet","double"):
            emit(typ.kind)
        fields.append("    "+("@key " if m.annotations.get("key") else "")+typ.kind+" "+m.name+suffix+";")
    *modules,local=name.split("::")
    lines.extend("module "+part+" {" for part in modules)
    if decl.annotations.get("nested"):
        lines.append("@nested")
    lines.append("@appendable struct "+local+" {")
    lines.extend(fields)
    lines.append("};")
    lines.extend("};" for part in modules)
    emitted.add(name)

# Preserve the unmodified IDL and its closure for SMART data operations.
# The combined file below remains the byte-identical cross-vendor input.
raw=Path("benchmarks/vendors/original")
raw.mkdir(exist_ok=False)
for path in dependencies:
    target=raw/path.relative_to(root.resolve())
    target.parent.mkdir(parents=True,exist_ok=True)
    target.write_bytes(path.read_bytes())
(raw/"LICENSE").write_bytes(Path("tests/umaa/fixtures/6.0-exp/LICENSE").read_bytes())
(raw/"Telemetry.idl").write_bytes(Path("benchmarks/vendors/Telemetry.idl").read_bytes())
(raw/"Extra.idl").write_bytes(("\n".join(lines)+"\n").encode())
with (raw/"roots.tsv").open("w",encoding="utf8",newline="\n") as index:
    for topic,path in zip(topics,paths):
        print(topic,path.relative_to(root).as_posix(),sep="\t",file=index)
for topic in topics:
    if model.constants[topic+"Topic"]!=topic:
        raise ValueError(topic)
    emit(topic)
source=Path("benchmarks/vendors/Telemetry.idl")
combined=source.read_text()+"\n"+"\n".join(lines)+"\n"
# 각 벤더에 같은 모델을 전달한다. 독립 별칭의 이름은 이 프로필에서 측정하지 않는다.
parsed=Parser(combined).parse()
for name in emitted:
    if [(m.id,m.name,m.annotations) for m in parsed.declarations[name].members]!=[
            (m.id,m.name,m.annotations) for m in model.declarations[name].members]:
        raise ValueError(name)
# Match the embedded C++ raw string and the byte-exact binary-file read on Windows.
source.write_bytes(combined.encode("utf-8"))
print("UMAA roots",*topics,sep="\n")
print("Combined IDL",hashlib.sha256(source.read_bytes()).hexdigest())
