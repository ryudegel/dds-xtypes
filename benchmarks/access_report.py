"""Validate every timed phase before publishing any comparisons."""
import csv
import math
import sys
from statistics import median

if sys.argv[1:] not in (["local"], ["vendors"]):
    raise SystemExit("expected local or vendors")
vendors = sys.argv[1] == "vendors"
runs = 5 if vendors else 1
typed = ["Record1", "Record8", "Record9", "Record32", "Record128", "GnssFix", "Imu6", "Battery12"]
batches = dict.fromkeys(["Telemetry"] + typed + ["Block64", "Block1024"], 32)
batches.update(Block65536=4, Block1048576=1)
roots = list(batches) + ["TrackData"]
batches.update({f"TrackData{n}": 8 for n in (0, 10, 100)})
dynamic = ["xtypes_dynamic", "fastdds_dynamic"] if vendors else ["xtypes_dynamic"]
generated = ["xtypes_generated", "cyclone_idlc"] if vendors else ["xtypes_generated"]
phases = ["set_fields", "serialize_xcdr1", "deserialize_xcdr1", "serialize_xcdr2", "deserialize_xcdr2"]
expected = {(name, api, "idl_to_type"): 11 for api in dynamic for name in roots}
expected.update({(name, api, phase): 101 * batch for name, batch in batches.items()
                 for api in dynamic for phase in phases})
expected.update({(name, api, phase): 101 * 32 for name in typed
                 for api in generated for phase in ("set_fields", "get_fields")})
values = {key: [] for key in expected}
for i in range(1, runs + 1):
    seen = set()
    with open(f"access-{i}.csv", newline="") as stream:
        for row in csv.DictReader(stream):
            key = row["sample"], row["api"], row["phase"]
            ns = float(row["mean_ns"])
            if (key in seen or expected.get(key) != int(row["samples"])
                    or not math.isfinite(ns) or ns <= 0):
                raise ValueError((i, row))
            seen.add(key)
            values[key].append(ns)
    if seen != expected.keys():
        raise ValueError((i, expected.keys() - seen))


def table(title, names, apis, columns, divisor=1):
    print(f"\n### {title}\n")
    print("|Sample|API|" + "|".join(columns) + "|")
    print("|---|---|" + "---:|" * len(columns))
    for name in names:
        for api in apis:
            cells = [f"{median(values[name, api, phase])/divisor:.3f}" for phase in columns]
            print(f"|{name}|{api}|" + "|".join(cells) + "|")


print("## IDL application measurements")
print(f"Median of {runs} run mean(s). Lower is faster. No DDS transport.")
print("Both builders use the XTypes IDL parser. File reads use a warm OS cache.")
print("TrackData type creation is shared by all history lengths.")
table("1. File open through named type build (ms)", roots, dynamic, ["idl_to_type"], 1e6)
table("2–4. DynamicData field input and framed payload processing (ns/sample)", batches, dynamic, phases)
print("\nSerialization uses the XTypes PSM bridge or Fast DDS DynamicPubSubType. "
      "No comparable Cyclone DynamicData path in this suite.")
table("Generated field access only (ns/sample)", typed, generated, ["set_fields", "get_fields"])
