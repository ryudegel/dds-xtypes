# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Compare two validated runs from a single runner. Keep controls, units and policies distinct."""
import csv
import math
import os
from collections import defaultdict
from pathlib import Path
from statistics import median

runs = int(os.getenv("XTYPES_TRIALS", "5"))

def load(folder):
    values = defaultdict(list)
    limits = set()
    for i in range(runs):
        with (folder / f"static-{i}.csv").open() as stream:
            for api, name, version, _, *times in csv.reader(stream):
                # Expanded rows append the verified call count after the three timings.
                if len(times) == 4:
                    times.pop()
                if len(times) != 3:
                    raise ValueError(("invalid static timing row", api, name, version))
                for op, ns in zip(("set_fields", "serialize", "deserialize"), times):
                    values["static", name, version, op, api].append(float(ns))
        with (folder / f"access-{i+1}.csv").open() as stream:
            for row in csv.DictReader(stream):
                api, name, phase = row["api"], row["sample"], row["phase"]
                if phase.startswith("unsupported_"):
                    limits.add((api,name,phase))
                    continue
                op, _, version = phase.partition("_xcdr")
                mode = "bare" if api.endswith("_body") else "dynamic"
                if api in ("xtypes_generated","cyclone_idlc"):
                    mode = "typed"
                values[mode, name, version or "0", op, api].append(float(row["mean_ns"]))
    for key, trials in values.items():
        if len(trials)!=runs or any(not math.isfinite(v) or v<=0 for v in trials):
            raise ValueError(key)
    with (folder / "tails.csv").open() as stream:
        tails = {tuple(r[:6]):tuple(r[6:]) for r in list(csv.reader(stream))[1:]}
    return {k:median(v) for k,v in values.items()}, tails, limits, values

a, ta, ua, before = load(Path("paired"))
b, tb, ub, after = load(Path("."))
if a.keys()!=b.keys() or ta.keys()!=tb.keys() or ua!=ub:
    raise ValueError("baseline and current profile coverage differ")
with open("comparison-times.csv","w",newline="") as stream:
    out=csv.writer(stream)
    out.writerow("mode name xcdr phase api before_ns after_ns reduction_pct".split())
    for k in sorted(a):
        out.writerow([*k,a[k],b[k],100*(1-b[k]/a[k])])
with open("comparison-trials.csv","w",newline="") as stream:
    out=csv.writer(stream)
    out.writerow("mode name xcdr phase api trial before_ns after_ns reduction_pct".split())
    for k in sorted(a):
        for i,(old,new) in enumerate(zip(before[k],after[k]),1):
            out.writerow([*k,i,old,new,100*(1-new/old)])
with open("comparison-tails.csv","w",newline="") as stream:
    out=csv.writer(stream)
    out.writerow("mode name api xcdr phase policy before_p50 before_p99 before_calls after_p50 after_p99 after_calls".split())
    for k in sorted(ta):
        out.writerow([*k,*ta[k],*tb[k]])

if os.getenv("BENCH_PROFILE"):
    print(f"하드웨어 {os.environ['BENCH_MODEL']} · 측정 구성 {os.environ['BENCH_PROFILE'][:16]}\n")
    print("측정 구성이 다른 실행 간 순위는 직접 비교하지 않습니다. 같은 실행의 기준본으로 판단합니다.\n")
# The same static vendor executable is invoked twice in each pair.
# Retain every observation. Neither the score nor timing rows are filtered.
# Only label an XTypes measurement as a control if the whole executable matches.
hashes = {}
if Path("revisions.txt").is_file():
    for line in Path("revisions.txt").read_text().splitlines():
        parts = line.split()
        if len(parts)==2 and len(parts[0])==64:
            binary = parts[1]
            if os.name == "nt" and binary.endswith(".exe"):
                binary = binary[:-4]
            hashes[binary]=parts[0]

def identical(old, new):
    return old in hashes and hashes[old]==hashes.get(new)

same_static = {"FastDDS", "Cyclone"}
for api, target in (("Traditional","TRADITIONAL"), ("XTypes","XTYPES")):
    suffix = "-static/benchmarks/vendors/static_" + target
    if identical("before"+suffix, "build"+suffix):
        same_static.add(api)
same_access = identical("before-dynamic/benchmarks/vendors/vendor_access",
                        "build/benchmarks/vendors/vendor_access")
by_phase = defaultdict(list)
controls = []
with open("comparison-stability.csv", "w", newline="") as stream:
    out = csv.writer(stream)
    out.writerow("mode name xcdr phase api paired_median_pct paired_mad_pct first_half_pct second_half_pct same_binary".split())
    for key in sorted(a):
        shifts = [100*(1-y/x) for x,y in zip(before[key],after[key])]
        mid = median(shifts)
        mad = median(abs(x-mid) for x in shifts)
        control = key[4] in same_static if key[0]=="static" else same_access
        first, second = median(shifts[:runs//2]), median(shifts[-(runs//2):])
        out.writerow([*key, mid, mad, first, second, int(control)])
        if control:
            by_phase[key[0],key[3]].append((abs(first),abs(second),abs(mid),mad))
        if key[0]=="static" and key[4] in ("Cyclone","FastDDS"):
            controls.append(abs(mid))
if not controls:
    raise ValueError("missing static controls")
print(f"외부 정적 벤더 동일 실행 파일 대조군 {len(controls)}개에서 쌍별 변화율 중앙값의 절댓값이 "
      f"5% 이상인 항목은 {sum(x>=5 for x in controls)}개입니다. 전체 중앙값은 {median(controls):.2f}%입니다.\n")
print("### 동일 바이너리 측정 편차\n")
print("항목별 쌍별 변화율 중앙값의 절댓값을 구하고, 경로와 연산별 중앙값을 표시합니다.\n")
print("|경로|연산|항목 수|전반|후반|전체|MAD 중앙값 (%p)|전체 5% 이상|")
print("|---|---|---:|---:|---:|---:|---:|---:|")
for (mode,phase), samples in sorted(by_phase.items()):
    first, second, change, spread = zip(*samples)
    print(f"|{mode}|{phase}|{len(change)}|{median(first):.2f}%|{median(second):.2f}%|{median(change):.2f}%|{median(spread):.2f}|{sum(x>=5 for x in change)}|")
print("\n동일 실행 파일의 차이도 점수와 회귀 경고에 포함합니다. 원시값은 comparison-trials.csv에 보존합니다.\n")
if median(controls) >= 5:
    print("::warning::Large shifts on identical static vendor executables. Review comparison-stability.csv")
print(f"## 동일 CPU {os.environ['BENCH_CPU']} · {os.environ['BASELINE_SHA'][:8]} → {os.environ['GITHUB_SHA'][:8]}")
print(f"{runs}회 중앙값(ns)과 시간 단축률. Fast DDS와 Cyclone은 같은 버전을 재측정했습니다. 전체 결과는 comparison-times.csv와 comparison-tails.csv에 있습니다.")
for mode,title,apis in [
    ("static","정적",("Traditional","XTypes","FastDDS","Cyclone")),
    ("dynamic","동적",("xtypes_dynamic","xtypes_modern","fastdds_dynamic","cyclone_dynamic"))]:
    print(f"\n### {title} · XCDR2\n\n|표본|항목|Traditional|Modern|Fast DDS|Cyclone|")
    print("|---|---|---:|---:|---:|---:|")
    for name in sorted({k[1] for k in a if k[0]==mode}):
        for phase,label in [("set_fields","입력"),("serialize","직렬화"),("deserialize","역직렬화")]:
            version="0" if mode=="dynamic" and phase=="set_fields" else "2"
            keys=[(mode,name,version,phase,api) for api in apis]
            if not any(k in a for k in keys):
                continue
            cells=[f"{a[k]:.2f} → {b[k]:.2f} ({1-b[k]/a[k]:+.1%})" if k in a else "지원 안 됨" for k in keys]
            print(f"|{name.split('::')[-1]}|{label}|"+ "|".join(cells)+"|")

# Give each sample one vote. Never let large payloads dominate the result.
print(f"\n### XCDR2 유형별 검토 · 같은 CPU에서 {runs}회 교대 측정\n")
print("양수는 단축률입니다. 전체 회차의 80% 이상 느리고 중앙값 기준 5% 이상 늘어난 항목을 별도로 표시합니다. 이 표시는 원인 판정이 아닙니다.\n")
print("|구분|매핑|항목|단축 표본 / 전체|변화율 중앙값|가장 낮은 변화율|반복 저하|")
print("|---|---|---|---:|---:|---|---|")
for mode,title,apis in [("static","정적",("Traditional","XTypes")),
                        ("dynamic","동적",("xtypes_dynamic","xtypes_modern"))]:
    for api,mapping in zip(apis,("Traditional","Modern")):
        for phase,label in (("set_fields","입력"),("serialize","직렬화"),("deserialize","역직렬화")):
            version="0" if mode=="dynamic" and phase=="set_fields" else "2"
            keys=[k for k in a if k[0]==mode and k[2:]==(version,phase,api)]
            changes={k:1-b[k]/a[k] for k in keys}
            worst=min(changes,key=changes.get)
            slower=[k[1].split("::")[-1] for k in keys if changes[k]<=-0.05 and
                    sum(y>x for x,y in zip(before[k],after[k]))*5>=4*runs]
            print(f"|{title}|{mapping}|{label}|{sum(v>0 for v in changes.values())}/{len(keys)}|"
                  f"{median(changes.values()):+.1%}|{worst[1].split('::')[-1]} {changes[worst]:+.1%}|"
                  f"{', '.join(sorted(slower)) or '—'}|")

print("\n### 정적 TrackData · XCDR2 회차별 단축률\n")
print("|표본|항목|매핑|단축 횟수|최솟값 / 중앙값 / 최댓값|")
print("|---|---|---|---:|---:|")
for name in ("TrackData-0","TrackData-1","TrackData-10","TrackData-37","TrackData-100"):
    for phase,op in (("serialize","직렬화"),("deserialize","역직렬화")):
        for api,label in (("Traditional","Traditional"),("XTypes","Modern")):
            k=("static",name,"2",phase,api)
            changes=[1-new/old for old,new in zip(before[k],after[k])]
            print(f"|{name}|{op}|{label}|{sum(v>0 for v in changes)}/{runs}|{min(changes):+.1%} / {median(changes):+.1%} / {max(changes):+.1%}|")

print("\n### Block 1 MiB · XCDR2 본문만 비교 (ns)\n")
print("|항목|Traditional|Modern|Cyclone IDLC 본문|Cyclone 런타임 본문|")
print("|---|---:|---:|---:|---:|")
for phase,label in (("serialize","직렬화"),("deserialize","역직렬화")):
    keys=[("bare","Block1048576","2",phase,api)
          for api in ("xtypes_body","xtypes_modern_body","cyclone_body","cyclone_runtime_body")]
    cells=[f"{a[k]:.2f} → {b[k]:.2f} ({1-b[k]/a[k]:+.1%})" for k in keys]
    print(f"|{label}|"+ "|".join(cells)+"|")
print("캡슐화와 필드 입력은 제외했습니다. Fast DDS의 프레임 포함 시간은 위 동적 표에서 비교합니다.")
print("\n### Block 1 MiB · XCDR2 역직렬화 (ns, 재사용)\n")
print(f"{runs}회 평균의 중앙값과 별도 호출 분포를 구분합니다. P50·P99는 개별 호출을 별도 측정했습니다.\n")
print("|경로|매핑·벤더|회차 평균의 중앙값 전 → 후|단축 횟수|P50 전 → 후|P99 전 → 후|")
print("|---|---|---:|---:|---:|---:|")
for mode,path,apis in [
    ("dynamic","프레임 포함",(("xtypes_dynamic","Traditional"),("xtypes_modern","Modern"),("fastdds_dynamic","Fast DDS"))),
    ("bare","본문",(("xtypes_body","Traditional"),("xtypes_modern_body","Modern"),("cyclone_body","Cyclone IDLC"),("cyclone_runtime_body","Cyclone 런타임")))]:
    for api,label in apis:
        k=(mode,"Block1048576","2","deserialize",api)
        t=(mode,k[1],api,k[2],k[3],"reuse")
        wins=sum(new<old for old,new in zip(before[k],after[k]))
        print(f"|{path}|{label}|{a[k]:.1f} → {b[k]:.1f}|{wins}/{runs}|{ta[t][0]} → {tb[t][0]}|{ta[t][1]} → {tb[t][1]}|")
print("\n### 동적 XCDR2 · 재사용 시 할당 호출 수 (회/표본)\n")
print("|표본|항목|Traditional|Modern|Fast DDS|Cyclone|")
print("|---|---|---:|---:|---:|---:|")
for name,phase in sorted({(k[1],k[4]) for k in ta if k[0]=="dynamic" and k[3] in ("0","2") and k[5]=="reuse"}):
    cells=[]
    for api in ("xtypes_dynamic","xtypes_modern","fastdds_dynamic","cyclone_dynamic"):
        k=("dynamic",name,api,"0" if phase=="set_fields" else "2",phase,"reuse")
        cells.append(f"{ta[k][2]} → {tb[k][2]}" if k in ta and ta[k][2] and tb[k][2] else "측정 없음")
    print(f"|{name.split('::')[-1]}|{phase}|"+ "|".join(cells)+"|")
