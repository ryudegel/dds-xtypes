# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Inventory test entry points and direct API references, including indirect consumers."""
import collections
import re
import subprocess
import sys

patterns = {
    "URI": r"\b(?:create_type_w_uri\w*|load_types?|load_uri)\s*\(",
    "document": r"\b(?:create_type_w_document\w*|load_type_from_document)\s*\(",
    "parser": r"\b(?:TypeParser|IdlTypeParser|XmlTypeSource|load_named_document|load_document|ExternalTypeLoading)\b",
    "shared": r"\b(?:bench_schema|load_public|load_peer|load_xml|ScopedIdlImport|classic|parse_idl)\b",
    "builder": r"\b(?:DynamicTypeBuilderFactory|create_struct_type|create_union_type|TypeBuilder|TypeArena|ModelArena|StructSpec|TypeGraphDraft|TypeFactory|create_type|make_type|dds_dynamic_type_create|cyclone_build)\b",
    "metadata": r"\b(?:TypeObject|TypeLookup|TypeInformation|create_type_w_type_object|TypeIdentifier)\w*",
    "data": r"\b(?:NativeData|DynamicType|DynamicData|DynamicDataFactory|create_data|TypeRef|NativeSample)\w*",
    "fixture": r"\.(?:idl|xml)\b",
}
rx = {k: re.compile(v) for k, v in patterns.items()}
for rev in sys.argv[1:]:
    tree = subprocess.check_output(["git","ls-tree","-r","-z",rev])
    selected = []
    for record in tree.split(b"\0"):
        if not record:
            continue
        meta, name = record.split(b"\t",1)
        path = name.decode()
        if b" blob " in meta and path.endswith((".c",".cc",".cpp",".cxx",".hpp",".h",".hh",".hxx",".ipp",".inl",".py",".cmake","CMakeLists.txt")):
            selected.append((path,meta.split()[-1]))
    data = subprocess.check_output(["git","cat-file","--batch"],input=b"".join(h+b"\n" for _,h in selected))
    pos = 0
    counts = collections.Counter()
    print("REV",rev,"scanned",len(selected))
    for path, oid in selected:
        end = data.index(b"\n",pos)
        sha,kind,size = data[pos:end].split()
        assert sha == oid and kind == b"blob"
        pos = end+1
        source = data[pos:pos+int(size)].decode(errors="replace")
        pos += int(size)+1
        if not re.search(r"test|bench|consumer|interop|verification|example|sample|adapter|fixture|tools/codegen",path,re.I):
            continue
        matches = []
        for k, pattern in rx.items():
            lines = [str(n) for n,line in enumerate(source.splitlines(),1) if pattern.search(line.split("//",1)[0])]
            if lines:
                counts[k] += 1
                matches.append(k+"="+",".join(lines))
        counts["files"] += 1
        print("PATH",path,*matches or ["indirect-or-no-direct-marker"],sep="\t")
    print("TOTAL",rev,dict(counts))
