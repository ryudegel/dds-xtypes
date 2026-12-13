#!/usr/bin/env python3
"""Reproducible generation of split draft headers, diagrams and dependency audit.
This is not production CMake, link or ABI verification. R2 draft DTO is isolated; production DTO migration remains an explicit gate.
"""
import argparse, html, json, re, subprocess
from pathlib import Path
from collections import OrderedDict
P = Path(__file__).resolve().parent
p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True,help='Pinned xtypes checkout');p.add_argument('--check',action='store_true');args=p.parse_args()
raw=(P/'CONTRACTS.md').read_text(); mods=OrderedDict()
for m in re.finditer(r'^## (\w+) \| ([^\n]+?) \| ([^\n]+)\n```cpp\n(.*?)\n```',raw,re.M|re.S):
    n,d,r,c=m.groups();mods[n]=(d.split(',') if d!='-' else [],r,c)
assert len(mods)==42  # 41 active incl external CDR; historical GEN retained
extras={'FND_GRAPH':['dds/xtypes/detail/TypeGraph.hpp'],'MDL':['dds/xtypes/detail/TypeArena.hpp','dds/xtypes/detail/DeclarationMetadata.hpp'],'VIEW':['dds/xtypes/detail/TypeRef.hpp','dds/xtypes/detail/TypeView.hpp'],'BLD_CORE':['dds/xtypes/detail/TypeGraphDraft.hpp','dds/xtypes/detail/TypeBuilderCore.hpp'],'BLD_SCOPE':['dds/xtypes/detail/ScopeRegistry.hpp']}
for d in ('contracts','diagrams','audit'): (P/d).mkdir(exist_ok=True)
def closure(n,trail=()):
    assert n not in trail,trail+(n,)
    return set(mods[n][0]).union(*(closure(x,trail+(n,)) for x in mods[n][0]))
cs={n:sorted(closure(n)) for n in mods}
assert set(cs['STAT'])=={'COMMON','CDR'}
assert set(cs['SUP_STATIC'])=={'STAT','SUP_COMMON','COMMON','CDR'}
assert set(cs['SUP_COMMON'])=={'COMMON'}
assert all('GEN' not in cs[n] for n in mods if n!='GEN')
assert set(cs['SIZE'])=={'IR','WIRE_SCHEMA','COMMON','CDR'}
assert not set(cs['GEN'])&{'DAT','DYN'}
assert 'TOBJ_IMPORT' not in cs['API_INTEROP']
assert not any(x.startswith('API_') for x in cs['SUP_DYNAMIC'])
for n in ('DYN','TW','LOOK'):
    assert not any(x.startswith('BLD') for x in cs[n])
assert not any(x.startswith('TOBJ') for x in cs['DYN'])
assert not set(cs['MATCH'])&{'DAT','DYN','STAT','BLD_CORE','BLD_SCOPE'}
assert 'API_MODERN' not in cs['API_TRAD_FULL'] and 'API_TRAD' not in cs['API_MODERN_FULL']
(P/'audit/dependency_closure.json').write_text(json.dumps(cs,indent=2)+'\n')
std=['array','cstddef','cstdint','memory','optional','string','string_view','variant','vector']
# Only COMMON owns standard includes, target DAG records explicit dependencies.
for n,(deps,role,code) in mods.items():
    inc=''.join(f'#include "{d}.hpp"\n' for d in deps)
    if n=='COMMON': inc+=''.join(f'#include <{x}>\n' for x in std)
    inc+=''.join(f'#include <{x}>\n' for x in extras.get(n,[]))
    (P/'contracts'/f'{n}.hpp').write_text('#pragma once\n// R2 DESIGN ONLY: '+role+'\n'+inc+'namespace dds::xtypes::design_r2 {\n'+code+'\n}\n')
# Overview shows modules and class names. Detailed diagrams list declaration/field text; dependencies are module-level, not inferred inheritance.
q=lambda x:json.dumps(x,ensure_ascii=False)
classes={n:re.findall(r'\b(?:class|struct)\s+(\w+)\s*(?:final\s*)?(?::\s*[^\n{]+)?\{',c) for n,(_,_,c) in mods.items()}
base=['digraph X {','rankdir=LR; graph [fontname="DejaVu Sans", bgcolor="white", pad="0.2"]; node [shape=box,style="rounded,filled",fillcolor="#eef4fa",fontname="DejaVu Sans",fontsize=10]; edge [color="#637b91",arrowsize=.6];']
for n,(ds,r,c) in mods.items(): base.append(f'{n} [label={q(n+chr(10)+r)}];')
for n,(ds,r,c) in mods.items():
    for d in ds:base.append(f'{n} -> {d};')
base.append('}');(P/'diagrams/modules.dot').write_text('\n'.join(base)+'\n')
# Class-level nodes with type-reference relations derived from declarations.
records={}
for n,(_,_,c) in mods.items():
    for match in re.finditer(r'(?m)^\s*(?:class|struct)\s+(\w+)\s*(?:final\s*)?(?::\s*[^\n{]+)?\{',c):
        name=match.group(1); begin=match.end(); depth=1; pos=begin
        while pos<len(c) and depth:
            depth+=(c[pos]=='{')-(c[pos]=='}');pos+=1
        if name!='State':records[name]=(n,c[match.start():pos+1].strip())
    for name in re.findall(r'using (?:detail|type_object_preview)::(\w+)',c):
        records[name]=(n,'existing production: '+name)
lines=['digraph X {','rankdir=LR; graph [compound=true]; node [shape=box,style="rounded,filled",fillcolor="#edf3f8",fontname="DejaVu Sans",fontsize=10]; edge [color="#6b7b8b",arrowsize=.6];']
for n in mods:
    members=[name for name,(module,_) in records.items() if module==n]
    if not members:continue
    lines.append(f'subgraph cluster_{n} {{ label={q(n)}; color="#9eb4c8";')
    for name in members:lines.append(f'C_{name} [label={q(name)}];')
    lines.append('}')
for name,(module,decl) in records.items():
    for target in records:
        if target!=name and re.search(r'\b'+re.escape(target)+r'\b',decl):
            lines.append(f'C_{name} -> C_{target} [style=dashed];')
lines.append('}');(P/'diagrams/classes_overview.dot').write_text('\n'.join(lines)+'\n')
(P/'audit/CLASS_CONTRACT_INDEX.json').write_text(json.dumps({k:{'module':v[0],'declaration':v[1]} for k,v in records.items()},indent=2)+'\n')
for n,(ds,r,c) in mods.items():
    # Field/signature sheet: one node per declaration group separated by blank or }; ; all text shown (not a UML semantic relation assertion).
    seg=[];cur=[];depth=0
    for line in c.splitlines():
        cur.append(line);depth+=line.count('{')-line.count('}')
        if depth==0:
            seg.append('\n'.join(cur));cur=[]
    if cur:seg.append('\n'.join(cur))
    a=['digraph X {','rankdir=TB; node [shape=box, fontname="DejaVu Sans Mono",fontsize=9,style="rounded,filled",fillcolor="#f0f5f9"];',f'M [label={q(n+chr(10)+r)},fillcolor="#d9e9f6"];']
    for i,chunk in enumerate(seg):
        a.extend([f'C{i} [label={q(chunk)}];',f'M -> C{i} [arrowhead=none,color="#b4c3d0"];'])
    for d in ds:a.extend([f'D_{d} [label={q(d)},fillcolor="#e0eee4"];',f'M -> D_{d};'])
    a.append('}');(P/'diagrams'/f'{n}.dot').write_text('\n'.join(a)+'\n')
for f in (P/'diagrams').glob('*.dot'):subprocess.run(['dot','-Tsvg',str(f),'-o',str(f.with_suffix('.svg'))],check=True)
page=['<!DOCTYPE html><html lang="ko"><meta charset="utf-8"><title>DDS XTypes R2</title><style>body{font:15px system-ui;max-width:1200px;margin:auto;padding:2rem;background:#f9fbfd;color:#1c3044}pre{background:white;border:1px solid #d0dbe6;padding:1em;overflow:auto}details{background:white;border:1px solid #d0dbe6;padding:1em;margin:1em 0}svg{max-width:100%;height:auto}summary{font-weight:bold;cursor:pointer}a{color:#135c91}</style><h1>DDS XTypes R2 목표 설계</h1><p>설계 진행 후보 — D1 No-Go. 실구현 및 표준 적합성 검증 완료가 아님.</p>']
def svg(n):return '<svg'+(P/'diagrams'/f'{n}.svg').read_text().split('<svg',1)[1]
for n in ('modules','classes_overview'):page+=['<h2>'+n+'</h2>',svg(n)]
page+=['<h2>모듈별 선언 및 책임</h2>']
for n,(ds,r,c) in mods.items():page += [f'<details id="{n}"><summary>{n} — {html.escape(r)}</summary><p>Dependencies: {html.escape(", ".join(ds))}</p>',svg(n),'<pre>'+html.escape(c)+'</pre></details>']
page.append('</html>');(P/'XTypes_R2.html').write_text('\n'.join(page))
if args.check:
    from concurrent.futures import ThreadPoolExecutor
    def one(pair):
        compiler,n=pair
        cmd=[compiler,'-std=c++17','-Wall','-Wextra','-Werror','-fsyntax-only','-x','c++','-I',str(P/'contracts')]
        if n not in ('COMMON','CDR','STAT','SUP_STATIC','SUP_COMMON','TOBJ_DTO','TW','TYPEID','LOOK'):cmd+=['-I',str(args.source/'include')]
        r=subprocess.run(cmd+['-'],input=f'#include "{n}.hpp"\n',text=True,capture_output=True)
        return f'{compiler} {n}: '+('PASS' if r.returncode==0 else 'FAIL\n'+r.stderr),bool(r.returncode)
    pairs=[(compiler,n) for compiler in ('g++','clang++') for n in mods]
    with ThreadPoolExecutor(max_workers=4) as pool: result=list(pool.map(one,pairs))
    logs=[r[0] for r in result]; fail=sum(r[1] for r in result)
    (P/'audit/SYNTAX.txt').write_text('\n'.join(logs)+f'\nFailures: {fail}\n')
    print('syntax',len(logs)-fail,'/',len(logs));assert not fail
print('modules',len(mods),'edges',sum(len(d) for d,_,_ in mods.values()),'all required logical closure checks PASS')
