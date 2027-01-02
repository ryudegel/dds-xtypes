# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Inventory outside the timed children. Run from the repository root."""
import csv
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
import zipfile

OUT = Path('_a09')
XML = Path('_rti/datamodel/umaa/xml_flat')
IDL = Path('_umaa')


def prepare_inputs():
    sys.path.insert(0, 'tools/codegen')
    from idl_model import COMMENTS
    OUT.mkdir()
    fixture = Path('tests/umaa/fixtures/6.0-exp')
    archive = fixture/'umaa-6.0-idl-with-exp-services.zip'
    if hashlib.sha256(archive.read_bytes()).hexdigest() != '15e71e24df4663e8b4891c461f0e37823bce5087f0b5d5a52667f3c25cb56d08':
        raise ValueError('fixture hash')
    with zipfile.ZipFile(archive) as z:
        if z.read("LICENSE").replace(b"\r\n", b"\n") != (fixture/"LICENSE").read_bytes().replace(b"\r\n", b"\n"):
            raise ValueError('license')
        for path in z.namelist():
            if path.startswith('UMAA/') and path.endswith('.idl'):
                z.extract(path, IDL)
    expected = set()
    for fmt, base in [('idl', IDL), ('xml', XML)]:
        topics = {}
        files = sorted(base.rglob('*.idl') if fmt == 'idl' else base.glob('*.xml'))
        if fmt == 'xml':
            # The upstream index includes itself. Keep cycle checks intact.
            index = XML/'include_all.xml'
            refs = [e.attrib['file'].removeprefix('./') for e in ET.parse(index).iter('include')]
            if sorted(refs) != sorted(f.name for f in files) or len(files) != 595:
                raise ValueError('unexpected RTI index')
            files.remove(index)
        with (OUT/(fmt+'.txt')).open('w', encoding='utf8', newline='\n') as stream:
            for file in files:
                if fmt == 'idl':
                    src = COMMENTS.sub(lambda m: m[0] if m[0].startswith('"') else ' ',
                                       file.read_text(encoding='utf-8-sig'))
                    names = re.findall(r'\bconst\s+string\s+\w+Topic\s*=\s*"([:\w]+)"\s*;', src)
                else:
                    names = [json.loads(c.attrib['value']) for c in ET.parse(file).iter('const')
                             if c.get('type') == 'string' and c.get('name','').endswith('Topic')]
                path = file.relative_to(base).as_posix()
                print(path, *[n.removeprefix('::') for n in names], sep='\t', file=stream)
                for n in names:
                    name = n.removeprefix('::')
                    if name in topics:
                        raise ValueError(name)
                    topics[name] = path
        print(fmt, len(files), len(set(topics.values())), len(topics), sum(f.stat().st_size for f in files))
        if fmt == 'idl':
            expected = set(topics)
            if len(files) != 594 or len(expected) != 397:
                raise ValueError('IDL inventory')
        if set(topics) != expected:
            raise ValueError('different topic set')


def prepare():
    # SDK 소비자는 입력만 준비한다. 내부 성능 실행에서만 a09 타깃을 추가한다.
    prepare_inputs()
    with Path('CMakeLists.txt').open('a') as f:
        f.write("""
add_executable(a09 tests/umaa/perf.cpp)
target_link_libraries(a09 PRIVATE xtypes_xml_frontend dds::xtypes_type_parser)
if(MSVC)
  target_link_libraries(a09 PRIVATE psapi)
  target_link_options(a09 PRIVATE /STACK:16777216)
endif()
""")


def run():
    exe = next(Path('build').rglob('a09.exe' if sys.platform == 'win32' else 'a09'))
    modes = [('idl', 'batch'), ('idl', 'topic'), ('xml', 'batch'), ('xml', 'topic')]
    failed = set()
    with (OUT/'results.csv').open('w', newline='') as stream:
        w = csv.writer(stream)
        w.writerow('trial format mode topics ms parse_ms peak_KiB start_KiB retained_KiB reads unique bytes includes distinct_includes duplicate_includes declarations distinct_names'.split())
        for i in range(7):
            for fmt, mode in (modes if i % 2 else reversed(modes)):
                if (fmt, mode) in failed:
                    continue
                p = subprocess.run([exe, fmt, mode, IDL if fmt == 'idl' else XML, str(i)],
                                   text=True, stdout=subprocess.PIPE)
                print(i, fmt, mode, p.returncode, p.stdout.strip())
                if p.returncode:
                    failed.add((fmt, mode))
                    continue
                values = p.stdout.strip().split()
                if len(values) != (14 if i == 0 else 6) or values[0] != '397':
                    raise ValueError(values)
                w.writerow([i, fmt, mode, *values, *([''] * (14-len(values)))])
                stream.flush()
    if failed:
        raise RuntimeError(failed)


if __name__ == '__main__':
    {'prepare': prepare, 'prepare-inputs': prepare_inputs, 'run': run}[sys.argv[1]]()
