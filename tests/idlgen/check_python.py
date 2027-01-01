# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Run with python3 -S before any C++ toolchain step."""
import json
import xml.etree.ElementTree as ET
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[2]
tool = root / "tools/codegen/xtypes_idlgen.py"
here = Path(__file__).resolve().parent


def invoke(*args, ok=True):
    result = subprocess.run([sys.executable, "-S", "-B", str(tool), *map(str, args)],
                            text=True, capture_output=True)
    if (result.returncode == 0) != ok:
        raise RuntimeError((args, result.stdout, result.stderr))
    if not ok and "Traceback" in result.stderr:
        raise RuntimeError(result.stderr)


def check_split_xml(directory, profile):
    """진입 XML에서 모든 참조를 따라가며 공유 파일과 식별자 표기를 검증한다."""
    source = directory / "idl"
    output = directory / "model.xml"
    entry = source / "root.idl"
    for subdir in ("left", "right", "shared"):
        (source / subdir).mkdir(parents=True)
    entry.write_text('#include "left/Types.idl"\n#include "right/Types.idl"\n'
                     'struct Example { Left a; Right b; };\n')
    for side in ("Left", "Right"):
        (source / side.lower() / "Types.idl").write_text(
            '#include "shared/Types.idl"\nstruct ' + side + ' { _Shared value; };\n')
    (source / "shared/Types.idl").write_text('struct _Shared { long id; };\n')
    args = ("--xml", "--preserve-includes", "--profile", profile, "-I", source, entry, "-o", output)
    invoke(*args)
    include = "include2" if profile == "omg" else "include"

    def check_document(path, expected):
        doc = ET.parse(path)
        if [d.get("name") for d in doc.findall(".//{*}struct")] != [expected]:
            raise RuntimeError(f"incorrect declaration in {path}")
        refs = []
        for node in doc.findall(".//{*}" + include):
            ref = Path(node.attrib["file"])
            if ref.anchor or ".." in ref.parts:
                raise RuntimeError(f"unusable local XML include: {ref}")
            refs.append(path.parent / ref)
        return refs

    left, right = check_document(output, "Example")
    shared, = check_document(left, "Left")
    spelling = "_Shared" if profile == "rti" else "Shared"
    if check_document(right, "Right") != [shared] or check_document(shared, spelling):
        raise RuntimeError("split XML lost the shared dependency")
    for parent in (left, right):
        ref = ET.parse(parent).find(".//{*}member").get("nonBasicTypeName")
        if ref != ("_Shared" if profile == "rti" else "::Shared"):
            raise RuntimeError("inconsistent spelling of a cross-file type")
    first = {p: p.read_bytes() for p in directory.rglob("*.xml")}
    invoke(*args)
    if len(first) != 4 or first != {p: p.read_bytes() for p in directory.rglob("*.xml")}:
        raise RuntimeError("unstable split XML output")

    # Keep the original layout when every edge already points down the tree.
    entry.write_text('#include "shared/Types.idl"\nstruct Example { _Shared value; };\n')
    invoke(*args)
    if check_document(output, "Example") != [directory / "shared/Types.xml"]:
        raise RuntimeError("changed an existing downward include")


with tempfile.TemporaryDirectory() as tmp:
    directory = Path(tmp)
    for profile in ("omg", "rti"):
        check_split_xml(directory / profile, profile)
    out = directory / "types.hpp"
    extra = directory / "Extra.idl"
    extra.write_text("module More { @final struct Envelope { ::Example::Device sample; }; };")
    for mode in ("--traditional","--modern"):
        dep = directory / "types.d"
        args = [mode, "-I", here/"shared", here/"Device.idl", extra, "-o", out, "--depfile", dep]
        invoke(*args)
        first = out.read_bytes()
        if b"Envelope" not in first or "Types.idl" not in dep.read_text():
            raise RuntimeError("missing transitive declaration or dependency")
        invoke(*args)
        if first != out.read_bytes():
            raise RuntimeError("unstable output")
        invoke(mode, root/"benchmarks/vendors/Telemetry.idl", "--metadata", "-o", out)
        if b"TypeSupport" not in out.read_bytes():
            raise RuntimeError("missing support")
    schema = root/"benchmarks/vendors/Telemetry.idl"
    invoke("--xml", schema, "-o", out)
    xml = ET.parse(out)
    track = xml.find(".//{*}struct[@name='TrackData']")
    if track is None or track.find("{*}member[@name='history']").get("sequenceMaxLength") != "100":
        raise RuntimeError("lost XML sequence bound")
    if xml.find(".//{*}struct[@name='Block1048576']/{*}member").get("arrayDimensions") != "1048576":
        raise RuntimeError("lost XML array")
    invoke("--json", "-DEXAMPLE_CAPACITY=8", "-I", here/"shared", here/"Device.idl", "-o", out)
    model = {d["name"]:d for d in json.loads(out.read_text())["types"]}
    if model["Additional::Children"]["target"]["bound"] != 8:
        raise RuntimeError("missing macro override")
    if model["Additional::Node"]["members"][0]["annotations"]["@Additional::Unit"]["value"] != "km":
        raise RuntimeError("lost custom annotation")
    if model["Additional::Choice"]["members"][1]["id"] != 12:
        raise RuntimeError("lost branch id")
    invoke("--modern", schema, out, "--support", "Bench::Block1048576")
    if "namespace generated::Bench::modern" not in out.read_text():
        raise RuntimeError("legacy support CLI failed")
    extra.write_text("typedef octet ByteAlias; const ByteAlias Top=255; const long Low=-2147483648; const uint64 Big=18446744073709551615;")
    for mode in ("--traditional","--modern","--xml"):
        invoke(mode,extra,"-o",out)
    previous = out.read_bytes()
    for bad in ['const octet TooBig=256;', 'const unsigned long Bad=-1;',
                'typedef int16 ShortAlias; const ShortAlias Bad=-32769;',
                'const int8 Bad=128;', 'const long Bad=2147483648;',
                'const uint64 Bad=18446744073709551616;', 'struct Missing;', 'struct Bad { Bad x; };',
                '#ifdef NEVER', '#define N N\nstruct Bad { long x[N]; };',
                '@mutable union Bad switch(long) { case 1: @id(0) long a; };', '#include "Extra.idl"', '#include "missing.idl"', 'struct Bad { long a; long a; };',
                'struct Bad { @id(1) long a; @id(1) long b; };',
                'struct Bad { sequence<long,0> values; };', 'struct Bad { Unknown type; };',
                'struct Bad { @key @optional long id; };', 'struct Bad { @unknown long x; };']:
        extra.write_text(bad)
        invoke("--modern",extra,"-o",out,ok=False)
        if out.read_bytes() != previous:
            raise RuntimeError("failed generation changed previous header")

# A single parse feeds both mappings and the original IDL metadata.
sys.path.insert(0, str(tool.parent))
from cpp_emitter import Cpp
from idl_model import Parser, sources
from xtypes_idlgen import schema_json

source = Parser(sources([here/"Device.idl"], [here/"shared"])[0]).parse()
original = schema_json(source)
classic = Cpp(source, False, True, True)
modern = Cpp(source, True, True, True)
for generator in (classic, modern):
    header = generator.render()
    if "_cxx_class" not in header or "_cxx__cxx_class" in header or schema_json(source) != original:
        raise RuntimeError("mapping changed the shared IDL model")
member = classic.model.declarations["Additional::Node"].members[0]
member.annotations["@Additional::Unit"]["value"] = "m"
if schema_json(source) != original or modern.model.declarations["Additional::Node"].members[0].annotations["@Additional::Unit"]["value"] != "km":
    raise RuntimeError("C++ mappings share mutable annotations")

print("Python-only IDL generation and negative checks passed")
