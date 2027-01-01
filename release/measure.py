# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Compare interleaved fresh processes, retaining all samples."""
import csv
import statistics
import subprocess
import sys

base, shared = sys.argv[1:]
def run(path):
    result = subprocess.check_output([path], text=True)
    return {name:float(ns) for name,ns in csv.reader(result.splitlines())}

run(base)
run(shared)
with open("timings.csv","w",newline="") as stream:
    rows = csv.writer(stream)
    rows.writerow(["round","first","metric","static_ns","shared_ns","change_pct"])
    pairs = {}
    for i in range(20):
        if i%2:
            b,a = run(shared),run(base)
        else:
            a,b = run(base),run(shared)
        if a.keys()!=b.keys() or not a:
            raise ValueError("benchmark metric mismatch")
        for key in a:
            change = (b[key]/a[key]-1)*100
            pairs.setdefault(key,[]).append((a[key],b[key],change))
            rows.writerow([i,"shared" if i%2 else "static",key,a[key],b[key],change])
    for key, values in pairs.items():
        print(key, "median static ns, shared ns, paired %",*[round(statistics.median(v),3) for v in zip(*values)])
