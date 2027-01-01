# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check the independent latency and allocator passes against the primary CSVs."""
import csv
import math
import os
from collections import defaultdict
from statistics import median

expected = set()
unsupported_fast = set()
with open("static-0.csv") as f:
    for api, name, version, *_ in csv.reader(f):
        for phase in ("set_fields", "serialize", "deserialize"):
            expected.add(("static", name, api, version, phase, "reuse"))
        expected.add(("static", name, api, version, "serialize", "fresh"))
with open("access-1.csv") as f:
    for row in csv.DictReader(f):
        api, name, phase = row["api"], row["sample"], row["phase"]
        if api=="fastdds_dynamic" and phase in ("unsupported_type","unsupported_fields"):
            unsupported_fast.add(name)
        if phase == "set_fields" and api in ("xtypes_modern", "xtypes_dynamic", "fastdds_dynamic"):
            expected.add(("dynamic", name, api, "0", phase, "reuse"))
        if "_xcdr" in phase:
            op, version = phase.split("_xcdr")
            kind = "bare" if api.endswith("_body") else "dynamic"
            expected.add((kind, name, api, version, op, "reuse"))
            if kind == "dynamic" and op == "serialize":
                expected.add((kind, name, api, version, op, "fresh"))

def read(path, width, runs):
    data = defaultdict(list)
    with open(path) as f:
        for row in csv.reader(f):
            values = list(map(float, row[6:]))
            if len(values) != width or not all(math.isfinite(x) and x >= 0 for x in values):
                raise ValueError(row)
            if width == 2 and values[1] < values[0]:
                raise ValueError(row)
            data[tuple(row[:6])].append(values)
    if data.keys() != expected:
        raise ValueError((path, expected ^ data.keys()))
    for key, values in data.items():
        if len(values) != runs:
            raise ValueError((path, key, len(values)))
    return data

runs = int(os.getenv("XTYPES_TRIALS", "5"))
times = read("probes.csv", 2, runs)
# Preserve all timing checks. Never substitute a zero count for the unavailable
# Linux-only allocation audit.
counts = None if os.name == "nt" else read("allocations.csv", 1, 1)
groups = defaultdict(dict)
with open("tails.csv", "w", newline="") as f:
    out = csv.writer(f)
    out.writerow("kind sample api xcdr phase buffer p50_ns p99_ns alloc_calls".split())
    for key in sorted(expected):
        p50, p99 = map(median, zip(*times[key]))
        calls = None if counts is None else counts[key][0][0]
        out.writerow([*key, p50, p99, calls])
        kind, name, api, version, phase, policy = key
        count_text = "미측정" if calls is None else f"{calls:g}"
        groups[kind, name, version, phase, policy][api] = f"{p50:g} / {p99:g} / {count_text}"

print(f"단일 호출 P50 ns / P99 ns / 할당 함수 호출 수. 시간은 201회씩 {runs}개 프로세스의 분위수 중앙값입니다.")
if counts is None:
    print("Windows에서는 Linux 전용 glibc 할당 계측을 실행하지 않아 할당 호출 수를 비워 둡니다.")
else:
    print("할당은 별도 실행에서 측정한 스레드의 malloc, calloc, realloc 8회 표본 평균입니다. — 는 비교 경로 없음입니다.")
for section, title, apis in [
    ("static","정적",["Traditional","XTypes","FastDDS","Cyclone"]),
    ("dynamic","동적",["xtypes_dynamic","xtypes_modern","fastdds_dynamic",None]),
    ("bare","1 MiB 본문 전용",["xtypes_body","xtypes_modern_body","cyclone_body","cyclone_runtime_body"])]:
    last = "Cyclone 생성 | Cyclone 런타임" if section == "bare" else "Fast DDS | Cyclone"
    print(f"\n## {title}\n\n| 표본 | XCDR | 단계 | 버퍼 | Traditional | Modern | {last} |")
    print("|---|---|---|---|---:|---:|---:|---:|")
    for (kind, name, version, phase, policy), cells in sorted(groups.items()):
        if kind == section:
            if name.startswith("UMAA::"):
                if kind=="static" and version=="1":
                    cells["Cyclone"]="지원 안 됨"
                if kind=="dynamic":
                    cells[None]="지원 안 됨"
                    if name in unsupported_fast:
                        cells["fastdds_dynamic"]="지원 안 됨"
            print(f"| {name.split('::')[-1]} | {version if version!='0' else '공통'} | {phase} | {policy} | "+
                  " | ".join(cells.get(api,"—") for api in apis)+" |")
