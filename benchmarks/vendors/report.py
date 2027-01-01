# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Report performance separately from functional test status."""
import csv
import math
from statistics import median

versions = ("XCDR1", "XCDR2")
phases = ("set_3_fields", "serialize", "deserialize", "round_trip")
apis = ("static", "dynamic", "dynamic_framed", "fastcdr", "fastdds_dynamic",
        "cyclone_static", "cyclone_runtime")
samples = {(v, a, p): [] for v in versions for a in apis for p in phases}
reuse_phases = ("serialize", "round_trip")
samples.update({(v, "static_reuse", p): [] for v in versions for p in reuse_phases})
for run in range(1, 6):
    seen = set()
    with open(f"vendor-{run}.csv", newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            key = row["version"], row["api"], row["phase"]
            ns = float(row["mean_ns"])
            size = 17 if key[0] == "XCDR1" else 13
            if key[1] in ("dynamic_framed", "fastdds_dynamic"):
                size += 4
            if (key not in samples or key in seen or not math.isfinite(ns) or ns <= 0
                    or int(row["payload_bytes"]) != size or int(row["samples"]) != 25856):
                raise ValueError(f"Invalid result in run {run}: {row}")
            samples[key].append(ns)
            seen.add(key)
    if seen != samples.keys():
        raise ValueError(f"Incomplete run {run}: {samples.keys() - seen}")

print("## Vendor comparison")
print("Median of five run means in ns/sample. Lower is better. Ratio = local / vendor.")
print("Target below 1.00 for each competitor. Shared-runner observations only.")
print("Cyclone runtime uses native fields and a dynamic descriptor, not DynamicData setters.")
print("Only runtime codec times are paired. Runtime field entry and round trip are reference only.\n")
print("|Format|Phase|Local path|Vendor path|Local ns|Vendor ns|Ratio|Target|")
print("|---|---|---|---|---:|---:|---:|---|")
for version in versions:
    for phase in phases:
        for local, vendor in (("static", "fastcdr"), ("static", "cyclone_static"),
                              ("dynamic_framed", "fastdds_dynamic"), ("dynamic", "cyclone_runtime")):
            x = median(samples[version, local, phase])
            y = median(samples[version, vendor, phase])
            result = "faster" if x < y else "not met"
            if vendor == "cyclone_runtime" and phase in ("set_3_fields", "round_trip"):
                result = "reference"
            print(f"|{version}|{phase}|{local}|{vendor}|{x:.3f}|{y:.3f}|{x/y:.4f}|{result}|")

print("\n## Reusable static writer")
print("Separate reference measurements. The local native writer reuses the output vector. Vendor baselines use fresh output.")
print("These ratios do not count toward the 28 original targets.\n")
print("|Format|Phase|Reuse ns|Baseline|Baseline ns|Reuse / baseline|")
print("|---|---|---:|---|---:|---:|")
for version in versions:
    for phase in reuse_phases:
        x = median(samples[version, "static_reuse", phase])
        for baseline in ("static", "fastcdr", "cyclone_static"):
            y = median(samples[version, baseline, phase])
            print(f"|{version}|{phase}|{x:.3f}|{baseline}|{y:.3f}|{x/y:.4f}|")
