"""Compare two validated runs from a single runner. Keep controls, units and policies distinct."""
import csv
import math
import os
from collections import defaultdict
from pathlib import Path
from statistics import median

def load(folder):
    values = defaultdict(list)
    limits = set()
    for i in range(5):
        with (folder / f"static-{i}.csv").open() as stream:
            for api, name, version, _, *times in csv.reader(stream):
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
        if len(trials)!=5 or any(not math.isfinite(v) or v<=0 for v in trials):
            raise ValueError(key)
    with (folder / "tails.csv").open() as stream:
        tails = {tuple(r[:6]):tuple(r[6:]) for r in list(csv.reader(stream))[1:]}
    return {k:median(v) for k,v in values.items()}, tails, limits

a, ta, ua = load(Path("paired"))
b, tb, ub = load(Path("."))
if a.keys()!=b.keys() or ta.keys()!=tb.keys() or ua!=ub:
    raise ValueError("baseline and current profile coverage differ")
with open("comparison-times.csv","w") as stream:
    out=csv.writer(stream)
    out.writerow("mode name xcdr phase api before_ns after_ns reduction_pct".split())
    for k in sorted(a):
        out.writerow([*k,a[k],b[k],100*(1-b[k]/a[k])])
with open("comparison-tails.csv","w") as stream:
    out=csv.writer(stream)
    out.writerow("mode name api xcdr phase policy before_p50 before_p99 before_calls after_p50 after_p99 after_calls".split())
    for k in sorted(ta):
        out.writerow([*k,*ta[k],*tb[k]])

print(f"## 동일 CPU {os.environ['BENCH_CPU']} · {os.environ['BASELINE_SHA'][:8]} → {os.environ['GITHUB_SHA'][:8]}")
print("5회 중앙값(ns)과 시간 단축률. Fast DDS와 Cyclone은 같은 버전을 재측정했습니다. 전체 결과는 comparison-times.csv와 comparison-tails.csv에 있습니다.")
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
