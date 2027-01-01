# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Compare interleaved fresh processes, retaining all samples."""
import csv
import math
import os
import statistics
import subprocess
import sys

# 두 리비전의 동일 소비자를 비교할 때도 표본 수와 실행 순서, 판정 기준은 유지한다.
revisions = sys.argv[1:2] == ["--revisions"]
base, shared = sys.argv[2:] if revisions else sys.argv[1:]
left, right = ("before", "after") if revisions else ("static", "shared")
def run(path):
    result = subprocess.check_output([path], text=True)
    metrics = {}
    for name, ns in csv.reader(result.splitlines()):
        value = float(ns)
        if not name or name in metrics or not math.isfinite(value) or value <= 0:
            raise ValueError(f"invalid timing {name!r} {ns!r}")
        metrics[name] = value
    if not metrics:
        raise ValueError("empty benchmark output")
    return metrics

expected = run(base).keys()
if expected != run(shared).keys():
    raise ValueError("warmup metric mismatch")
with open("revision-pairs.csv" if revisions else "timings.csv","w",newline="") as stream:
    rows = csv.writer(stream)
    rows.writerow(["round","first","metric",left+"_ns",right+"_ns","change_pct"])
    pairs = {}
    for i in range(20):
        if i%2:
            b,a = run(shared),run(base)
        else:
            a,b = run(base),run(shared)
        if a.keys()!=expected or b.keys()!=expected:
            raise ValueError("benchmark metric mismatch")
        for key in a:
            change = (b[key]/a[key]-1)*100
            pairs.setdefault(key,[]).append((a[key],b[key],change))
            rows.writerow([i,right if i%2 else left,key,a[key],b[key],change])

# Highlight repeatable shifts for inspection. A runner comparison is not
# a release decision, particularly across different machines or compilers.
for key, values in pairs.items():
    x, y, changes = zip(*values)
    middle = statistics.median(changes)
    mad = statistics.median(abs(x-middle) for x in changes)
    slower = sum(x>0 for x in changes)
    print(key, f"median {left} ns, {right} ns, paired %, MAD pp, slower",
          round(statistics.median(x),3),round(statistics.median(y),3),
          round(middle,3),round(mad,3),slower)
    if middle >= 5 and slower >= 16:
        message = f"{key} {middle:+.2f}% paired median, slower in {slower}/{len(values)}"
        print(("::warning::" if os.getenv("GITHUB_ACTIONS") else "REVIEW ") + message)
