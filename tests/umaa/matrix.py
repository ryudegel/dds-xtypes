# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check each directed edge from its actual consumer's status."""
import csv
import subprocess
import sys

ENDPOINTS = ("idl","xml","traditional","modern")
META = ("xml-generate","matrix-idl","xml-create","xml-descriptors","metadata-idl","metadata-xml",
        "minimal-id","complete-id","minimal-objects","complete-objects",
        "idl-minimal-key","idl-full-key")


def outputs(args):
    p = subprocess.run(args,capture_output=True,text=True,timeout=180)
    data = dict(line.split("\t",1) for line in p.stdout.splitlines() if "\t" in line)
    if p.returncode and (p.returncode!=1 or not any(s.startswith("FAIL") for s in data.values())):
        raise RuntimeError(f"exit {p.returncode} {p.stderr[:300]}")
    return data


def execute(cases,idls,targets,build,gen,idl,row,command):
    for name,path in cases.items():
        try:
            command([sys.executable,"-B",gen/"xtypes_idlgen.py","--xml","-I",idl,
                     "-o",path/"model.xml",idls[name]])
            row(name,"xml-generate","PASS")
        except Exception as exc:
            row(name,"xml-generate","FAIL "+str(exc))
            continue
        try:
            data=outputs([build/"umaa_dynamic",name,idl,idls[name].relative_to(idl),str(path)+"/","matrix"])
            for stage,status in data.items():
                if not stage.startswith("coverage:"):
                    row(name,stage,status)
        except Exception as exc:
            row(name,"matrix-process","FAIL "+str(exc))
    # Wait until both static mappings and XML have written their own samples.
    for target,(_,group,mode) in targets.items():
        if not (build/target).is_file():
            continue
        try:
            data=outputs([build/target,"--peers"])
            for key,status in data.items():
                name,stage=key.split("#",1)
                if name not in group:
                    raise ValueError("unexpected peer topic "+name)
                row(name,mode+"-from-"+stage,status)
        except Exception as exc:
            for name in group:
                row(name,mode+"-peers","FAIL "+str(exc))


def stages(src,dst,p):
    if src=="idl":
        yield p+"-verify"
    elif src=="xml":
        yield "xml-self-"+p+"-verify"
    else:
        yield src+"-"+p+"-send"
    if src==dst:
        return
    if dst=="xml":
        yield src+"-to-xml-"+p+"-verify"
    elif dst=="idl":
        yield ("xml-to-idl-" if src=="xml" else src+"-reverse-")+p+"-verify"
    elif src=="idl":
        yield dst+"-"+p+"-receive"
        yield dst+"-"+p+"-match"
    else:
        yield dst+"-from-"+src+"-"+p


def report(directory,by_topic,pairs,problems):
    matrix={(s,d):0 for s in ENDPOINTS for d in ENDPOINTS}
    success=0
    with (directory/"matrix.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["topic","sender","receiver","profile","result"])
        for name,values in sorted(by_topic.items()):
            complete=all(values.get(k)=="PASS" for k in META) and all(v=="PASS" for k,v in values.items() if not k.startswith(("rti-","omg-tree-")))
            for src,dst in matrix:
                for p in pairs:
                    status="PASS"
                    for k in stages(src,dst,p):
                        if values.get(k)!="PASS":
                            status=k+" "+values.get(k,"BLOCKED")
                            complete=False
                            break
                    writer.writerow([name,src,dst,p,status])
                    matrix[src,dst]+=int(status=="PASS")
            success+=int(complete)
    if success!=397:
        problems.append("incomplete matrix or metadata")
    lines=["","## UMAA interoperability",f"All checks passed for {success} / 397 topics.",
           "",f"Passed samples per direction (out of {len(pairs)*397})","",
           "|TX / RX|"+"|".join(ENDPOINTS)+"|","|---|---:|---:|---:|---:|"]
    for s in ENDPOINTS:
        lines.append("|"+s+"|"+"|".join(str(matrix[s,d]) for d in ENDPOINTS)+"|")
    lines.extend(["","|Metadata stage|Passed topics|","|---|---:|"])
    for k in META:
        lines.append(f"|{k}|{sum(v.get(k)=='PASS' for v in by_topic.values())}|")
    return lines

def profiles(cases,idls,targets,build,gen,idl,row,command,pairs,report_dir):
    """Repeat only XML edges. No generated substitute for an absent RTI document."""
    import xml.etree.ElementTree as ET
    from collections import defaultdict
    import json
    original = defaultdict(list)
    root = idl.parent/"_rti/datamodel/umaa/xml_flat"
    for file in sorted(root.glob("*.xml")):
        try:
            for node in ET.parse(file).iter("const"):
                if node.get("type")=="string" and node.get("name","").endswith("Topic"):
                    original[json.loads(node.attrib["value"]).removeprefix("::")].append(file)
        except Exception as exc:
            row("inventory","rti-"+file.name,"FAIL "+str(exc))
    if set(original)!=set(cases) or any(len(v)!=1 for v in original.values()):
        row("inventory","rti-topics",f"FAIL {len(original)} names, expected exactly one entry for each IDL topic")
    with (report_dir/"xml-profiles.csv").open("w") as stream:
        out=csv.writer(stream)
        out.writerow(["topic","source","stage","result"])
        for variant in ("omg-tree","rti-generated","rti-original"):
            print("Checking",variant,flush=True)
            profile="omg" if variant=="omg-tree" else "rti"
            results={name:{} for name in cases}
            for name,path in cases.items():
                data=results[name]
                try:
                    for pair in ("idl-minimal","idl-full"):
                        for i in range(4):
                            (path/f"{pair}{i}.xml").unlink(missing_ok=True)
                    if variant=="rti-original":
                        file,=original[name]
                    else:
                        file=path/variant/"model.xml"
                        command([sys.executable,"-B",gen/"xtypes_idlgen.py","--xml","--preserve-includes",
                                 "--profile",profile,"-I",idl,"-o",file,idls[name]])
                    data["input"]="PASS"
                    data.update((k,v) for k,v in outputs([build/"umaa_dynamic",name,idl,
                        idls[name].relative_to(idl),str(path)+"/","matrix",file,profile]).items()
                        if not k.startswith("coverage:"))
                except Exception as exc:
                    data["process"]="FAIL "+str(exc)[:350]
            for target,(_,group,mode) in targets.items():
                if not (build/target).is_file():
                    continue
                try:
                    for key,status in outputs([build/target,"--peers"]).items():
                        name,stage=key.split("#",1)
                        if name not in group:
                            raise ValueError("unexpected topic")
                        if stage.startswith("xml-"):
                            results[name][mode+"-from-"+stage]=status
                except Exception as exc:
                    for name in group:
                        results[name][mode+"-process"]="FAIL "+str(exc)[:350]
            for name,data in results.items():
                groups={"metadata":("input",*META[1:])}
                for src,dst in [(src,"xml") for src in ENDPOINTS]+[("xml",dst) for dst in ENDPOINTS if dst!="xml"]:
                    groups[src+"-to-"+dst]=[list(stages(src,dst,p))[-1] for p in pairs]
                for group,keys in groups.items():
                    for key in keys:
                        data.setdefault(key,"BLOCKED prerequisite")
                    row(name,variant+"-"+group,next((data[k] for k in keys if data[k]!="PASS"),"PASS"))
                for stage,status in data.items():
                    out.writerow([name,variant,stage,status])
                row(name,variant+"-overall",next((v for v in data.values() if v!="PASS"),"PASS"))
            stream.flush()
