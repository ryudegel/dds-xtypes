# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Run one dynamic import per IDL topic constant, including multi-topic files."""
import csv
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from collections import Counter

ROOT = Path(__file__).resolve().parents[2]
GEN = ROOT / "tools/codegen"
sys.path.insert(0, str(GEN))
from idl_model import COMMENTS, TOKEN
from cpp_emitter import escaped
from static_samples import emit_samples
import matrix
from idl_model import Parser, sources

EXTRA = "--profiles" in sys.argv
MATRIX = EXTRA or "--matrix" in sys.argv

MODES = ("traditional","modern") if MATRIX or "--static" in sys.argv else ()
PROFILES = ("xcdr1-le","xcdr1-be","xcdr2-le","xcdr2-be")
SAMPLES = ("idl-minimal","idl-full")
PAIRS = [s+"-"+p for s in SAMPLES for p in PROFILES]
STATIC = [p+"-default" for p in PROFILES] + [
    pair+"-"+op for pair in PAIRS for op in ("send","receive","match")]
STATIC.extend(s+"-key" for s in SAMPLES)
REVERSE = ["idl-create",*(s+"-reference" for s in SAMPLES)] + [
    pair+"-"+op for pair in PAIRS for op in ("load","decode","verify")]
REQUIRED = ["generate","samples","build",*STATIC,*("reverse-"+s for s in REVERSE)]

IDL = ROOT / "_umaa"
WORK = ROOT / "_cases"
REPORT = ROOT / "_report"
BUILD = ROOT / "build"
TOPIC = re.compile(r'\bconst\s+string\s+(\w+Topic)\s*=\s*"([:\w]+)"\s*;')
NAME = re.compile(r"[a-zA-Z_]\w*(?:::[a-zA-Z_]\w*)*", re.ASCII)
rows = []
problems = []
coverage = {}
STEPS = ["idl-create","idl-annotations"]
for sample in SAMPLES:
    STEPS.extend([sample+"-input",sample+"-check"])
    for profile in PROFILES:
        STEPS.extend(f"{sample}-{profile}-{op}" for op in ("encode","decode","verify"))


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


def inventory():
    # Only the literal values select topic roots. Do not promote helper
    # structures to topics or infer a topic from its file name.
    for path in sorted((IDL/"UMAA").rglob("*.idl")):
        text = COMMENTS.sub(lambda m: m[0] if m[0].startswith('"') else " ",
                            path.read_text(encoding="utf-8-sig"))
        relative = path.relative_to(IDL).as_posix()
        files[relative] = {"includes":re.findall(r'^\s*#include\s+"([^"]+)"',text,re.M),
                           "topics":[]}
        for constant, value in TOPIC.findall(text):
            name = value.removeprefix("::")
            if not NAME.fullmatch(name) or name in topics:
                row(name, "inventory", "FAIL duplicate or invalid topic "+relative)
                continue
            topics.add(name)
            idls[name] = path
            files[relative]["topics"].append(dict(constant=constant,type=name))
    (REPORT/"inventory.json").write_text(json.dumps(files,indent=2))
    if len(files)!=594 or len(topics)!=397:
        row("inventory","counts",f"FAIL {len(files)} files, {len(topics)} unique topics")
    if not topics:
        raise RuntimeError("no topic constants")
    return sorted(topics)


def annotations(path, name):
    # Independent source witness for this fixture's direct @key/@optional fields.
    text = COMMENTS.sub(lambda m: m[0] if m[0].startswith('"') else " ",
                        path.read_text(encoding="utf-8-sig"))
    leaf = re.escape(name.split("::")[-1])
    match = re.search(r"\bstruct\s+"+leaf+r"\b[^;{]*\{([^{}]*)\}",text,re.S)
    if not match:
        raise ValueError("cannot find topic struct "+name)
    for field in match[1].split(";"):
        tokens = TOKEN.findall(field.split("[")[0])
        if tokens:
            yield f"{tokens[-1].removeprefix('_')} {int('@key' in field)} {int('@optional' in field)}\n"


def prepare(name,directory):
    directory.mkdir()
    path = idls[name]
    try:
        (directory/"annotations").write_text("".join(annotations(path,name)))
    except ValueError as exc:
        row(name,"member-inventory","FAIL "+str(exc))
    result = subprocess.run([BUILD/"umaa_dynamic",name,IDL,path.relative_to(IDL),str(directory)+"/"],
                            capture_output=True,text=True,timeout=90)
    outcomes = dict(line.split("\t",1) for line in result.stdout.splitlines() if "\t" in line)
    for label,values in outcomes.items():
        if label.startswith("coverage:"):
            stage = label.removeprefix("coverage:")
            if outcomes.get(stage)=="PASS":
                coverage[name,stage] = tuple(map(int,values.split(",")))
    for step in STEPS:
        row(name,step,outcomes.get(step,"BLOCKED exit "+str(result.returncode)))
    if result.returncode and all(outcomes.get(step)=="PASS" for step in STEPS):
        row(name,"process","FAIL "+str(result.returncode))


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
            mid = len(group)//2
            generate(group[:mid],mode,key+"a")
            generate(group[mid:],mode,key+"b")
            return
        row(group[0],mode+"-generate","FAIL "+str(exc).split("error: ")[-1])
        return
    try:
        (directory/"samples.hpp").write_text(emit_samples(paths,IDL,mode=="modern"))
    except Exception as exc:
        for name in group:
            row(name,mode+"-samples","FAIL "+str(exc))
        return
    for name in group:
        row(name,mode+"-samples","PASS")
    target = "umaa_"+mode+key
    lines = ['#include "static.hpp"', 'int main(int argc,char**){']
    model = Parser(sources(paths,[IDL])[0]).parse()
    for full in model.const_decls:
        value = model.constants[full]
        symbol = "::"+escaped(full)
        if isinstance(value,str):
            lines.append(f'  if ({symbol} != {json.dumps(value,ensure_ascii=False)}) return 3;')
        elif isinstance(value,(int,float)):
            lines.append(f'  static_assert({symbol} == static_cast<decltype(+{symbol})>({json.dumps(value)}));')
    for name in group:
        lines.append(f'  exercise_static<::{escaped(name)}>("{name}","{cases[name]}/","{mode}",argc==2);')
    lines.append('}')
    (directory/"main.cpp").write_text("\n".join(lines))
    targets[target] = (directory, group, mode)


def build():
    config = []
    for target,(path,group,mode) in targets.items():
        config.extend([f'add_executable({target} EXCLUDE_FROM_ALL "{path}/main.cpp")',
                       f'target_include_directories({target} PRIVATE "{path}" "{ROOT}/tests/umaa")',
                       f'target_link_libraries({target} PRIVATE dds::xtypes)',
                       f'target_compile_options({target} PRIVATE -O0)'])
    (BUILD/"umaa.cmake").write_text("\n".join(config))
    command(["cmake","-S",".","-B",BUILD])
    if not targets:
        row("all","static","FAIL no generated targets")
        return
    print(f"Building {len(targets)} generated C++ consumers",flush=True)
    with (WORK/"build.log").open("w") as log:
        result=subprocess.run(["ninja","-C",BUILD,"-k","0","-j2",*targets],stdout=log,stderr=log)
    if result.returncode:
        row("all","compile","FAIL one or more consumers")
        errors=[line[:300] for line in (WORK/"build.log").read_text(errors="replace").splitlines()
                if "error:" in line or "FAILED:" in line]
        (REPORT/"compile.txt").write_text("\n".join(errors[:1000]))
    for target,(_,group,mode) in targets.items():
        print(f"Checking {target} ({len(group)} topics)",flush=True)
        built=(BUILD/target).is_file()
        for name in group:
            row(name,mode+"-build","PASS" if built else "FAIL "+target)
        if not built:
            continue
        try:
            output=command([BUILD/target])
            status=dict(line.split("\t",1) for line in output.splitlines() if "\t" in line)
        except Exception as exc:
            for name in group:
                row(name,mode+"-process","FAIL "+str(exc))
            continue
        for name in group:
            for stage in STATIC:
                row(name,mode+"-"+stage,status.get(name+"#"+stage,"FAIL missing result"))
            try:
                result=subprocess.run([BUILD/"umaa_dynamic",name,IDL,idls[name].relative_to(IDL),
                                       str(cases[name])+"/",mode],capture_output=True,text=True,timeout=90)
                checks=dict(line.split("\t",1) for line in result.stdout.splitlines() if "\t" in line)
                for stage in REVERSE:
                    row(name,mode+"-reverse-"+stage,checks.get(stage,"BLOCKED exit "+str(result.returncode)))
                if result.returncode and all(checks.get(stage)=="PASS" for stage in REVERSE):
                    row(name,mode+"-process","FAIL exit "+str(result.returncode))
            except Exception as exc:
                row(name,mode+"-process","FAIL "+str(exc))


def cross_summary(by_topic,complete):
    summary=["","## Static and dynamic interoperability (topics)",
             "|Mapping|Generated|Built|Default|Static samples|Dynamic to static|Static to dynamic|Same bytes|Complete|",
             "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    both=complete.copy()
    for mode in MODES:
        def passed(stages):
            return {name for name,values in by_topic.items()
                    if all(values.get(mode+"-"+stage)=="PASS" for stage in stages)}
        success=complete & passed(REQUIRED)
        success.difference_update(n for n,v in by_topic.items() if mode+"-process" in v)
        both &= success
        counts=[len(passed(["generate"])),len(passed(["build"])),
                len(passed([p+"-default" for p in PROFILES]))]
        for prefix,op in (("","send"),("","receive"),("reverse-","verify"),("","match")):
            counts.append(len(passed([prefix+p+"-"+op for p in PAIRS])))
        summary.append("|"+mode+"|"+"|".join(map(str,counts+[len(success)]))+"|")
    summary.append(f"\nBoth mappings and dynamic passed for {len(both)} / {len(topics)} topics.")
    if len(both)!=397:
        problems.append("incomplete cross verification")
    return summary


def report(final=True):
    if final and MODES:
        seen={(n,s) for n,s,_ in rows}
        for mode in MODES:
            for name in sorted(topics):
                for stage in REQUIRED:
                    key=mode+"-"+stage
                    if (name,key) not in seen:
                        row(name,key,"BLOCKED prerequisite")
    if final and MATRIX:
        for name in sorted(topics):
            for stage in matrix.META:
                if (name,stage) not in seen:
                    row(name,stage,"BLOCKED prerequisite")
    with (REPORT/"results.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["type","stage","result"])
        writer.writerows(rows)
    with (REPORT/"coverage.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["topic","stage","keys_checked","optional_present","optional_absent",
                         "union_visits","branch_visits"])
        for (name,stage),values in sorted(coverage.items()):
            writer.writerow([name,stage,*values])
    if not final:
        return
    counts=Counter(stage for _,stage,_ in rows)
    by_topic={name:{} for name in topics}
    for name,stage,status in rows:
        if name in by_topic:
            by_topic[name][stage]=status
    with (REPORT/"topics.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["topic","file",*sorted(counts)])
        for name,values in sorted(by_topic.items()):
            writer.writerow([name,idls[name].relative_to(IDL),*(values.get(s,"") for s in sorted(counts))])
    passed=Counter(stage for _,stage,status in rows if status=="PASS")
    complete = set(topics)
    for step in STEPS:
        complete.intersection_update(n for n,s,v in rows if s==step and v=="PASS")
    complete.difference_update(name for name,stage,status in rows
                               if status!="PASS" and stage in ("process","dynamic","member-inventory"))
    blocked=Counter(stage for _,stage,status in rows if status.startswith("BLOCKED"))
    summary=["## UMAA",f"{len(topics)} unique topics in {len(set(idls.values()))} entry files",
             f"{len(files)} IDL files. Dependencies are not counted as topics.",
             f"Dynamic round trips and annotations passed for {len(complete)} / {len(topics)} topics.",
             "", "|Stage|Passed|Failed|Blocked|","|---|---:|---:|---:|"]
    if MODES:
        summary[4:4]=cross_summary(by_topic,complete)+["","## Dynamic stages"]
    for stage in STEPS+sorted(s for s in counts if s not in STEPS and not s.startswith(("traditional-","modern-","xml-","idl-to-xml-"))):
        total=counts[stage]
        summary.append(f"|{stage}|{passed[stage]}|{total-passed[stage]-blocked[stage]}|{blocked[stage]}|")
    summary.extend(["","Topics with actual values checked at least once (unique per row)",
                    "|Stage|Key|Optional present|Optional absent|Union|","|---|---:|---:|---:|---:|"])
    for suffix in ("-check","-verify"):
        totals=[len({n for (n,s),v in coverage.items() if s.endswith(suffix) and v[i]})
                for i in range(4)]
        summary.append("|"+("TX" if suffix=="-check" else "RX")+"|"+"|".join(map(str,totals))+"|")
        if not all(totals):
            problems.append("missing coverage "+suffix)
            summary.append("")
            summary.append("Missing required annotation or union coverage "+suffix)
    if MATRIX:
        summary.extend(matrix.report(REPORT,by_topic,PAIRS,problems))
    with open(os.environ["GITHUB_STEP_SUMMARY"],"a") as out:
        print("\n".join(summary),file=out)


topics, idls, files, cases, targets = set(), {}, {}, {}, {}
WORK.mkdir()
REPORT.mkdir()
if "--schema-only" in sys.argv:
    with (REPORT/"generation.csv").open("w") as stream:
        writer=csv.writer(stream)
        writer.writerow(["case","topic","layout","result"])
        for i,name in enumerate(inventory()):
            folder=WORK/str(i)
            for mode,destination in (("--flatten",folder),("--preserve-includes",folder/"omg-tree")):
                try:
                    command([sys.executable,"-B",GEN/"xtypes_idlgen.py","--xml",mode,
                             "-I",IDL,"-o",destination/"model.xml",idls[name]])
                    status="PASS"
                except Exception as exc:
                    status="FAIL "+str(exc)
                    problems.append(name)
                writer.writerow([i,name,mode,status])
    sys.exit(int(bool(problems)))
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
            done={stage for topic,stage,_ in rows if topic==name}
            for step in STEPS:
                if step not in done:
                    row(name,step,"BLOCKED process error")
    # Preserve the dynamic results even if compilation hits the job timeout.
    report(False)
    if MODES:
        names=list(cases)
        for mode in MODES:
            for i in range(0,len(names),12):
                generate(names[i:i+12],mode,str(i))
        report(False)
        build()
        if MATRIX:
            report(False)
            matrix.execute(cases,idls,targets,BUILD,GEN,IDL,row,command)
            if EXTRA:
                report(False)
                matrix.profiles(cases,idls,targets,BUILD,GEN,IDL,row,command,PAIRS,REPORT)
finally:
    report()
sys.exit(1 if problems else 0)
