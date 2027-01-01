# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Keep the additional profiles independent of the Telemetry targets."""
import csv
import math
from statistics import median

pairs = []
for n in (1, 8, 9, 32, 128):
    for phase in ("set_fields", "serialize", "deserialize", "round_trip"):
        pairs.append((f"Record{n}", phase, "dynamic", "fastdds", 4*n+4, 32))
        pairs.append((f"Record{n}", phase, "bare", "runtime", 4*n, 32))
for n, batch in ((64, 256), (1024, 256), (65536, 8), (1048576, 1)):
    for phase in ("serialize", "deserialize"):
        for vendor in ("fastcdr", "cyclone"):
            pairs.append((f"Block{n}", phase, "static", vendor, n, batch))

sensors = []
for name, n in (("GnssFix", 4), ("Imu6", 6), ("Battery12", 12)):
    for phase in ("set_fields", "serialize", "deserialize", "round_trip"):
        sensors.append((name, phase, "dynamic", "fastdds", 4*n+4, 32))
        sensors.append((name, phase, "bare", "runtime", 4*n, 32))

versions = ("XCDR1", "XCDR2")
expected = {(v, api+"_"+name, phase): (size, batch*101)
            for v in versions for name, phase, local, other, size, batch in pairs + sensors
            for api in (local, other)}
tracks = {}
for v in versions:
    rows = []
    for count in (0, 10, 100):
        body = 84 + count * (24 if v == "XCDR1" else 20)
        name = f"TrackData{count}"
        for phase in ("set_fields", "serialize", "deserialize", "round_trip"):
            for local, other, size in (("dynamic", "fastdds", body+4), ("bare", "cyclone", body)):
                rows.append((name, phase, local, other, size, 8))
                for api in (local, other):
                    expected[v, api+"_"+name, phase] = (size, 8*101)
    tracks[v] = rows
results = {k: [] for k in expected}
for i in range(1, 6):
    seen = set()
    with open(f"matrix-{i}.csv", newline="") as stream:
        for row in csv.DictReader(stream):
            key = row["version"], row["api"], row["phase"]
            ns = float(row["mean_ns"])
            if (key in seen or not math.isfinite(ns) or ns <= 0 or
                    expected.get(key) != (int(row["payload_bytes"]), int(row["samples"]))):
                raise ValueError((i, key, row))
            seen.add(key)
            results[key].append(ns)
    if seen != expected.keys():
        raise ValueError((i, expected.keys() - seen))

print("## Additional sample profiles")
print("Median of five run means in ns/sample. Ratios below 1 favor local.")
print("Dynamic uses RTPS framing. Bare compares with Cyclone runtime descriptors and native stores.")
print("Block uses fixed octets with no frame. Timing excludes data generation.")
def report(v, rows, title, filter_native):
    wins = total = 0
    print(f"\n### {v} {title}\n")
    print("|Sample|Phase|Bytes|Local|Vendor|Local ns|Vendor ns|Ratio|")
    print("|---|---|---:|---|---|---:|---:|---:|")
    for name, phase, local, other, size, batch in rows:
        x = median(results[v, local+"_"+name, phase])
        y = median(results[v, other+"_"+name, phase])
        reference = other in ("runtime", "cyclone") and phase in ("set_fields", "round_trip")
        if not (filter_native and reference):
            total += 1
            wins += x < y
        print(f"|{name}|{phase}|{size}|{local}|{other}|{x:.2f}|{y:.2f}|{x/y:.3f}|")
    print(f"\nLocal faster in {wins}/{total} comparisons.")


for v in versions:
    report(v, pairs, "(original matrix including native stores)", False)
    report(v, sensors, "fixed-point examples (runtime set and round trip excluded from score)", True)
    report(v, tracks[v], "TrackData by history length (generated Cyclone set and round trip excluded)", True)
