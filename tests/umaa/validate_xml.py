"""Offline validation against unmodified OMG schemas fetched by CI."""
import csv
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

with (report/"xsd.csv").open("w") as stream:
    out=csv.writer(stream)
    out.writerow(["case","file","result"])
    for folder in sorted(Path("_cases").iterdir()):
        if not folder.name.isdigit():
            continue
        flat,tree=Counter(),Counter()
        for kind,files in (("flat",[folder/"model.xml"]),("tree",sorted((folder/"omg-tree").rglob("*.xml")))):
            for file in files:
                try:
                    doc=ET.parse(str(file),ET.XMLParser(no_network=True,resolve_entities=False))
                    schema.assertValid(doc)
                    (flat if kind=="flat" else tree).update(constants(doc))
                    result="PASS"
                    passed[kind]+=1
                except Exception as exc:
                    result="FAIL "+str(exc)[:450]
                    errors+=1
                counts[kind]+=1
                out.writerow([folder.name,file,result])
        if not (folder/"omg-tree/model.xml").is_file() or not flat or flat!=tree:
            errors+=1
            out.writerow([folder.name,"constants","FAIL missing root or different declarations"])
        else:
            passed["constants"]+=1
with open(os.environ["GITHUB_STEP_SUMMARY"],"a") as out:
    print("## OMG XTypes 1.3 XML Schema",file=out)
    for k in ("flat","tree"):
        print(f"- {k} documents validated: {passed[k]} / {counts[k]}",file=out)
    print(f"- Constant declarations agree in {passed['constants']} / 397 cases",file=out)
sys.exit(int(bool(errors) or counts["flat"]!=397 or passed["constants"]!=397))
