# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""로컬 XSD를 이용해 토픽별로 단일 문서와 분리 문서를 검증한다."""
import csv
import json
from hashlib import sha256
import os
from pathlib import Path
import sys
from collections import Counter
from lxml import etree as ET

base=Path("_xsd").resolve()
class LocalSchema(ET.Resolver):
    def resolve(self,url,pubid,context):
        if url.split("/")[-1]!="dds-xtypes_type_definition_nonamespace.xsd":
            raise ValueError("unexpected XSD dependency")
        return self.resolve_filename(str(base/url.split("/")[-1]),context)

parser=ET.XMLParser(no_network=True,resolve_entities=False,load_dtd=False)
parser.resolvers.add(LocalSchema())
main=base/"dds-xtypes_type_definition.xsd"
report=Path("_report")
report.mkdir(exist_ok=True)
(report/"schema.sha256").write_text("".join(
    sha256(f.read_bytes()).hexdigest()+"  "+f.name+"\n" for f in sorted(base.glob("*.xsd"))))
schema=ET.XMLSchema(ET.fromstring(main.read_bytes(),parser,base_url=main.as_uri()))
errors=0
counts=Counter()
passed=Counter()
ns="{http://www.omg.org/dds}"
def constants(doc):
    def walk(node,scope):
        for item in node:
            if item.tag==ns+"module":
                yield from walk(item,scope+(item.get("name"),))
            elif item.tag==ns+"const":
                yield (scope,tuple(sorted(item.attrib.items())))
    return Counter(walk(doc.getroot(),()))

inventory=json.loads((report/"inventory.json").read_text())
topics=sorted(t["type"] for file in inventory.values() for t in file["topics"])
if len(topics)!=397 or len(set(topics))!=397:
    raise ValueError("Expected 397 distinct topic constants")
with (report/"xsd.csv").open("w") as stream, (report/"xsd-topics.csv").open("w") as summary:
    out=csv.writer(stream)
    totals=csv.writer(summary)
    out.writerow(["case","topic","layout","file","result"])
    totals.writerow(["topic","flat","tree","constants","overall"])
    for index,topic in enumerate(topics):
        folder=Path("_cases")/str(index)
        flat,tree=Counter(),Counter()
        checks=[]
        for kind,files in (("flat",[folder/"model.xml"]),("tree",sorted((folder/"omg-tree").rglob("*.xml")))):
            valid=True
            if kind=="tree" and folder/"omg-tree/model.xml" not in files:
                files.append(folder/"omg-tree/model.xml")
            for file in files:
                try:
                    doc=ET.parse(str(file),ET.XMLParser(no_network=True,resolve_entities=False))
                    schema.assertValid(doc)
                    (flat if kind=="flat" else tree).update(constants(doc))
                    result="PASS"
                    passed[kind]+=1
                except Exception as exc:
                    result="FAIL "+str(exc)[:450]
                    valid=False
                counts[kind]+=1
                out.writerow([index,topic,kind,file,result])
            checks.append(valid)
            passed[kind+"-topics"]+=int(valid)
        equal=bool(flat) and flat==tree
        passed["constants"]+=int(equal)
        checks.append(equal)
        passed["overall"]+=int(all(checks))
        totals.writerow([topic,*("PASS" if v else "FAIL" for v in checks+[all(checks)])])
with open(os.environ["GITHUB_STEP_SUMMARY"],"a") as out:
    print("## OMG XTypes 1.3 XML Schema",file=out)
    for k in ("flat","tree"):
        print(f"- {k} topics validated: {passed[k+'-topics']} / 397 ({passed[k]} / {counts[k]} documents)",file=out)
    print(f"- Constant declarations agree in {passed['constants']} / 397 cases",file=out)
    print(f"- All checks passed: {passed['overall']} / 397",file=out)
    print("\nSchema provenance\n\n```\n"+(report/"schema-source.txt").read_text()+"```",file=out)
sys.exit(int(passed["overall"]!=397))
