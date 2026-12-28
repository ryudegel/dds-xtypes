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

versions = ("XCDR1", "XCDR2")
expected = {(v, api+"_"+name, phase): (size, batch*101)
            for v in versions for name, phase, local, other, size, batch in pairs
            for api in (local, other)}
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
for v in versions:
    wins = 0
    print(f"\n### {v}\n")
    print("|Sample|Phase|Bytes|Local|Vendor|Local ns|Vendor ns|Ratio|")
    print("|---|---|---:|---|---|---:|---:|---:|")
    for name, phase, local, other, size, batch in pairs:
        x = median(results[v, local+"_"+name, phase])
        y = median(results[v, other+"_"+name, phase])
        wins += x < y
        print(f"|{name}|{phase}|{size}|{local}|{other}|{x:.2f}|{y:.2f}|{x/y:.3f}|")
    print(f"\nLocal faster in {wins}/{len(pairs)} comparisons.")
