# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Run after static_report.py and access_report.py in the same benchmark job."""
import csv
import math
import os
from pathlib import Path
from statistics import median


def measurements(folder):
    values = {}
    for run in range(5):
        with (folder / f"static-{run}.csv").open() as stream:
            for api, sample, version, _, *times in csv.reader(stream):
                if api not in ("Traditional", "XTypes") or version != "2":
                    continue
                if len(times) != 3:
                    raise ValueError(sample)
                for phase, ns in zip(("set_fields", "serialize_xcdr2", "deserialize_xcdr2"), times):
                    values.setdefault(("static", sample, api, phase), []).append(float(ns))
        with (folder / f"access-{run+1}.csv").open() as stream:
            for row in csv.DictReader(stream):
                if row["api"] in ("xtypes_dynamic", "xtypes_modern"):
                    key = ("dynamic", row["sample"], row["api"], row["phase"])
                    values.setdefault(key, []).append(float(row["mean_ns"]))
    return values


before, after = measurements(Path("paired")), measurements(Path("."))
print(f"## TrackData XCDR2 · CPU {os.environ['BENCH_CPU']} · ns")
print(f"\n{os.environ['BASELINE_SHA'][:8]} → {os.environ['GITHUB_SHA'][:8]} · "
      "5회 중앙값, 양수는 시간 단축. 입력은 인코딩 버전과 무관합니다.")
for mode, title, apis in (("static", "정적", ("Traditional", "XTypes")),
                          ("dynamic", "동적", ("xtypes_dynamic", "xtypes_modern"))):
    print(f"\n### {title} 타입\n")
    print("|이력|항목|Traditional 이전 → 현재|단축률|Modern 이전 → 현재|단축률|")
    print("|---:|---|---:|---:|---:|---:|")
    for count in (0, 10, 100):
        sample = ("TrackData-" if mode == "static" else "TrackData") + str(count)
        for phase, label in (("set_fields", "필드 입력"), ("serialize_xcdr2", "직렬화"),
                             ("deserialize_xcdr2", "역직렬화")):
            cells = [str(count), label]
            for api in apis:
                key = (mode, sample, api, phase)
                a, b = before[key], after[key]
                if len(a) != 5 or len(b) != 5 or not all(math.isfinite(t) and t > 0 for t in a+b):
                    raise ValueError(key)
                x, y = median(a), median(b)
                cells += [f"{x:,.2f} → {y:,.2f}", f"{1-y/x:+.1%}"]
            print("|" + "|".join(cells) + "|")
