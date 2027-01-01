# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Reuse the actual IDL sample files produced by suite.py in the same checkout."""
import csv
import json
from pathlib import Path
import subprocess
import xml.etree.ElementTree as ET

inventory = json.loads(Path('_report/inventory.json').read_text())
idl = {item['type']: path for path, record in inventory.items() for item in record['topics']}
xml = {}
for path in sorted(Path('_rti/datamodel/umaa/xml_flat').glob('*.xml')):
    for item in ET.parse(path).iter('const'):
        if item.get('type') == 'string' and item.get('name','').endswith('Topic'):
            name = json.loads(item.attrib['value']).removeprefix('::')
            if name in xml:
                raise ValueError('duplicate XML topic '+name)
            xml[name] = path
if len(idl) != 397 or idl.keys() != xml.keys():
    raise ValueError('original topic sets differ')

required = {'matrix-idl','xml-create','xml-descriptors','minimal-key','full-key'}
for direction in ('xml-self','idl-to-xml','xml-to-idl'):
    for sample in ('minimal','full'):
        for profile in ('xcdr1-le','xcdr1-be','xcdr2-le','xcdr2-be'):
            required.add(f'{direction}-idl-{sample}-{profile}-verify')
failures = 0
with Path('_report/original-wire.csv').open('w',newline='') as f:
    writer = csv.writer(f)
    writer.writerow(['topic','stage','result'])
    for i,name in enumerate(sorted(idl)):
        p = subprocess.run(['build/umaa_dynamic',name,'_umaa',idl[name],f'_cases/{i}/',
                            'original',xml[name],'rti'],text=True,capture_output=True,timeout=180)
        results = dict(line.split('\t',1) for line in p.stdout.splitlines() if '\t' in line)
        for stage in sorted(required):
            writer.writerow([name,stage,results.get(stage,'MISSING')])
        if p.returncode or any(results.get(stage)!='PASS' for stage in required):
            failures += 1
            if failures<=5:
                print(name,p.stderr[:500],[s for s in p.stdout.splitlines() if 'FAIL' in s][:4])
print(f'Original IDL/XML round trips, cross-reads, descriptors and keys: {397-failures}/397')
if failures:
    raise SystemExit(1)
