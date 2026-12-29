"""Inventory, exercise and report a pinned UMAA checkout. Run only in its CI job."""
import csv
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import Counter

ROOT = Path(__file__).resolve().parents[2]
GEN = ROOT / "tools/codegen"
sys.path.insert(0, str(GEN))
from idl_model import COMMENTS, TOKEN, sources
from cpp_emitter import escaped

UP = ROOT / "_umaa"
BASE = UP / "datamodel/umaa"
IDL = BASE / "idl"
XML = BASE / "xml_flat"
WORK = ROOT / "_cases"
REPORT = ROOT / "_report"
BUILD = ROOT / "build"
TOPIC = re.compile(r'\bconst\s+string\s+(\w+Topic)\s*=\s*"([:\w]+)"\s*;')
NAME = re.compile(r"[a-zA-Z_]\w*(?:::[a-zA-Z_]\w*)*", re.ASCII)
rows = []
problems = []


def row(name, stage, status):
    rows.append((name, stage, " ".join(status.split())[:450]))
    if status != "PASS":
        problems.append(name + " " + stage)


def command(args, timeout=90):
    p = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       text=True, errors="replace", timeout=timeout)
    if p.returncode:
        raise RuntimeError((p.stderr or p.stdout or "exit " + str(p.returncode))[:800])
    return p.stdout


def index_idl(path):
    text = COMMENTS.sub(lambda m: m[0] if m[0].startswith('"') else " ",
                        path.read_text(encoding="utf-8-sig"))
    tokens = TOKEN.findall(text)
    scopes = []
    for i, token in enumerate(tokens):
        if token == "{":
            scopes.append(tokens[i-1] if i >= 2 and tokens[i-2] == "module" else "")
        elif token == "}":
            scopes.pop()
        elif token in ("struct", "union") and tokens[i+2] != ";":
            yield "::".join([s for s in scopes if s]+[tokens[i+1]])
    for match in TOPIC.finditer(text):
        topics.add(match[2].lstrip(":"))


def index_xml(node, scope=()):
    for child in node:
        if child.tag == "module":
            yield from index_xml(child, scope+(child.attrib["name"],))
        elif child.tag in ("struct", "union"):
            yield "::".join(scope+(child.attrib["name"],))
        elif child.tag == "const" and child.get("name", "").endswith("Topic"):
            topics.add(child.attrib["value"].strip('"').lstrip(":"))


def types(path):
    root = ET.parse(path).getroot()
    body = root if root.tag == "types" else root.find("types")
    if body is None:
        raise ValueError("missing types in "+path.name)
    return body


def flags(body, name):
    for part in name.split("::"):
        body = next(node for node in body if node.get("name")==part and
                    node.tag in ("module","struct","union"))
    for member in body.findall("member"):
        key,optional = (int(member.get(flag,"false") in ("true","1")) for flag in ("key","optional"))
        yield f"{member.attrib['name']} {key} {optional}\n"


def expand_xml(path):
    # RTI wraps the type library in <dds>. Keep declarations and member
    # attributes, expand local includes once in the original order.
    result = ET.Element("types")
    done, active = set(), set()

    def visit(p):
        p = p.resolve(strict=True)
        if not p.is_relative_to(XML.resolve()) or p in active:
            raise ValueError("invalid XML include "+p.name)
        if p in done:
            return
        active.add(p)
        for child in types(p):
            if child.tag in ("include", "include2"):
                visit(p.parent / child.attrib["file"])
            else:
                result.append(child)
        active.remove(p)
        done.add(p)
    visit(path)
    return result


def inventory():
    domain = ET.parse(UP / "cpp/xml-app-framework/domain/umaa_domain_lib.xml")
    registrations = {r.attrib["name"]:r.attrib["type_ref"].lstrip(":")
                     for r in domain.iter("register_type")}
    declared = [(t.attrib["name"], registrations[t.attrib["register_type_ref"]])
                for t in domain.iter("topic")]
    topics.update(name for _, name in declared)
    if len(declared) != 397:
        row("domain", "topic count", "FAIL "+str(len(declared)))
    includes = list(ET.parse(XML/"include_all.xml").iter("include"))
    if len(includes) != 595:
        row("xml", "include count", "FAIL "+str(len(includes)))
    for entry in includes:
        if not (XML/entry.attrib["file"]).is_file():
            row(entry.attrib["file"], "include", "FAIL missing")
    for suffix, directory, target in (("idl", IDL, idls), ("xml", XML, xmls)):
        for path in sorted(directory.rglob("*."+suffix)):
            if path.name == "include_all.xml":
                continue
            try:
                names = list(index_idl(path) if suffix == "idl" else index_xml(types(path)))
                for name in names:
                    if name in target:
                        row(name, "duplicate-"+suffix, "FAIL "+path.name)
                    target[name] = path
                files[str(path.relative_to(BASE))] = names
            except Exception as exc:
                row(path.name, "index-"+suffix, "FAIL "+str(exc))
    manifest = sorted(topics | set(idls) | set(xmls))
    (REPORT/"inventory.json").write_text(json.dumps(dict(domain=declared, files=files,
        roots=manifest, topic_types=sorted(topics)), indent=2))
    if not manifest:
        raise RuntimeError("empty inventory")
    return manifest


def dynamic(name, directory, label):
    prefix = directory / label
    args = [BUILD/"umaa_dynamic", name, prefix.with_suffix(".idl"),
            prefix.with_suffix(".xml"), str(prefix)+"-"]
    result = subprocess.run(args, capture_output=True, text=True, timeout=90)
    outcomes = dict(line.split("\t", 1) for line in result.stdout.splitlines() if "\t" in line)
    for stage in ("idl","xml","idl-minimal","idl-full","xml-minimal","xml-full","idl-annotations","xml-annotations","equivalence"):
        row(name, label+"-"+stage, outcomes.get(stage, "FAIL blocked or process exit "+str(result.returncode)))
    if result.returncode and all(v == "PASS" for v in outcomes.values()):
        row(name,label+"-process","FAIL "+str(result.returncode))
    for mode in ("minimal","full"):
        a = [Path(str(prefix)+"-idl-"+mode+str(i)) for i in range(4)]
        b = [Path(str(prefix)+"-xml-"+mode+str(i)) for i in range(4)]
        same = all(x.exists() and y.exists() and x.read_bytes()==y.read_bytes() for x,y in zip(a,b))
        row(name,label+"-wire-"+mode,"PASS" if same else "FAIL missing or unequal bytes")
    return outcomes


def prepare(name, directory):
    directory.mkdir()
    raw, projected = directory/"raw.idl", directory/"projected.idl"
    if name in idls:
        try:
            source, _ = sources([idls[name]], [IDL])
            raw.write_text(source)
            projected.write_text(TOPIC.sub("", source))
        except Exception as exc:
            row(name, "idl-expand", "FAIL "+str(exc))
    else:
        row(name,"idl-index","FAIL missing")
    if name in xmls:
        try:
            annotations = "".join(flags(types(xmls[name]),name))
            for mode in ("raw","projected"):
                (directory/(mode+".xml.annotations")).write_text(annotations)
            root = expand_xml(xmls[name])
            ET.ElementTree(root).write(directory/"raw.xml",encoding="utf-8")
            for parent in root.iter():
                for item in list(parent):
                    if (item.tag=="const" and item.get("type")=="string" and
                        item.get("name","").endswith("Topic") and
                        NAME.fullmatch(item.get("value","").strip('"'))):
                        parent.remove(item)
            ET.ElementTree(root).write(directory/"projected.xml",encoding="utf-8")
        except Exception as exc:
            row(name, "xml-expand", "FAIL "+str(exc))
    else:
        row(name,"xml-index","FAIL missing")
    status = dynamic(name,directory,"raw")
    if status.get("idl")!="PASS" or status.get("xml")!="PASS":
        dynamic(name,directory,"projected")


def generate(group, mode, key):
    directory = WORK / (mode+key)
    directory.mkdir()
    paths = list(dict.fromkeys(idls[name] for name in group))
    cmd = [sys.executable, "-B", GEN/"xtypes_idlgen.py", "--"+mode, "--wire",
           "-I", IDL, "-o", directory/"model.hpp"]
    try:
        command(cmd+paths)
        for name in group:
            row(name,mode+"-generate","PASS")
    except Exception as exc:
        if len(group)>1:
            # A metadata-only failure is common. Diagnose the original files
            # individually, then compile a shared projected dependency graph.
            try:
                source,_ = sources(paths,[IDL])
                projected = directory/"group.idl"
                projected.write_text(TOPIC.sub("",source))
                command(cmd+[projected])
            except Exception:
                mid = len(group)//2
                generate(group[:mid],mode,key+"a")
                generate(group[mid:],mode,key+"b")
                return
            for name in group:
                try:
                    command(cmd[:-1]+[directory/"probe.hpp",idls[name]])
                    row(name,mode+"-generate","PASS")
                except Exception as single:
                    row(name,mode+"-generate","FAIL "+str(single))
                row(name,mode+"-projected-generate","PASS")
        else:
            name = group[0]
            row(name,mode+"-generate","FAIL "+str(exc))
            try:
                command(cmd+[cases[name]/"projected.idl"])
                row(name,mode+"-projected-generate","PASS")
            except Exception as diagnostic:
                row(name,mode+"-projected-generate","FAIL "+str(diagnostic))
                return
    target = "umaa_"+mode+key
    lines = ['#include "static.hpp"', 'int main(){']
    for name in group:
        lines.append(f'  exercise_static<::{escaped(name)}>("{name}","{cases[name]}/");')
    lines.append('}')
    (directory/"main.cpp").write_text("\n".join(lines))
    targets[target] = (directory, group, mode)


def build():
    config = []
    for target,(path,group,mode) in targets.items():
        config.extend([f'add_executable({target} EXCLUDE_FROM_ALL "{path}/main.cpp")',
                       f'target_include_directories({target} PRIVATE "{path}" "{ROOT}/tests/umaa")',
                       f'target_link_libraries({target} PRIVATE dds::xtypes_dynamic_primitive_xcdr2)',
                       f'target_compile_options({target} PRIVATE -O0)'])
    (BUILD/"umaa.cmake").write_text("\n".join(config))
    command(["cmake","-S",".","-B",BUILD])
    if not targets:
        row("all","static","FAIL no generated targets")
        return
    with (WORK/"build.log").open("w") as log:
        result=subprocess.run(["ninja","-C",BUILD,"-k","0","-j2",*targets],stdout=log,stderr=log)
    if result.returncode:
        row("all","compile","FAIL one or more consumers")
        errors=[line[:300] for line in (WORK/"build.log").read_text(errors="replace").splitlines()
                if "error:" in line or "FAILED:" in line]
        (REPORT/"compile.txt").write_text("\n".join(errors[:1000]))
    for target,(_,group,mode) in targets.items():
        try:
            output=command([BUILD/target])
            status=dict(line.split("\t",1) for line in output.splitlines() if "\t" in line)
            for name in group:
                row(name,mode+"-consumer",status.get(name,"FAIL missing result"))
                row(name,mode+"-cross",status.get(name+"#cross","FAIL missing result"))
        except Exception as exc:
            for name in group:
                row(name,mode+"-consumer","FAIL "+str(exc))


def report(final=True):
    with (REPORT/"results.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["type","stage","result"])
        writer.writerows(rows)
    if not final:
        return
    counts=Counter(stage for _,stage,_ in rows)
    passed=Counter(stage for _,stage,status in rows if status=="PASS")
    summary=["## UMAA",f"{len(topics)} topic types, {len(cases)} candidate roots",
             "Projected cases are diagnostic only. Missing stages fail the run.",
             "", "|Stage|Passed|Failed|","|---|---:|---:|"]
    for stage,total in sorted(counts.items()):
        summary.append(f"|{stage}|{passed[stage]}|{total-passed[stage]}|")
    with open(os.environ["GITHUB_STEP_SUMMARY"],"a") as out:
        print("\n".join(summary),file=out)


topics, idls, xmls, files, cases, targets = set(), {}, {}, {}, {}, {}
WORK.mkdir()
REPORT.mkdir()
try:
    for i,name in enumerate(inventory()):
        if not NAME.fullmatch(name):
            row(name,"identifier","FAIL unsupported")
            continue
        cases[name]=WORK/str(i)
        try:
            prepare(name,cases[name])
        except Exception as exc:
            row(name,"dynamic","FAIL "+str(exc))
    # Preserve the dynamic results even if compilation hits the job timeout.
    report(False)
    names=[name for name in cases if name in idls]
    for mode in ("traditional","modern"):
        for i in range(0,len(names),12):
            generate(names[i:i+12],mode,str(i))
    report(False)
    build()
finally:
    report()
sys.exit(1 if problems else 0)
