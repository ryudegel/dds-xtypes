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
if vendors:
    for name in roots:
        expected[name, "cyclone_dynamic", "idl_to_type"] = 11
        expected[name, "cyclone_dynamic", "register_descriptor"] = 1
    expected.update({("Block1048576", api, phase): 101
                     for api in ("xtypes_body", "cyclone_body", "cyclone_runtime_body")
                     for phase in ("serialize_xcdr2", "deserialize_xcdr2")})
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


print("## 공통 IDL 성능 비교")
print(f"실행 {runs}회 평균값의 중앙값입니다. 가장 짧은 시간을 굵게 표시합니다.")
print("IDL → 타입은 공통 XTypes 파서와 각 구현의 타입 구성을 포함합니다. 파일 캐시 예열 후 측정합니다.")
print("DynamicData는 4바이트 헤더를 포함합니다. RTPS 후행 패딩과 네트워크 전송은 제외합니다.")
if vendors:
    print("1 MiB CDR 본문 행은 Cyclone 생성 기술자, 런타임 CDR 행은 동적 기술자를 사용합니다.")
    print("시간비는 XTypes ÷ 해당 벤더입니다. 1보다 작으면 XTypes가 빠릅니다. — 는 해당 경로 미측정입니다.")
print("TrackData 타입 생성은 세 이력 길이에 공통입니다. Static은 생성 필드 접근만 비교합니다.\n")
labels = {
    "register_descriptor": "등록·기술자 생성",
    "idl_to_type": "IDL → 타입", "set_fields": "필드 입력", "get_fields": "필드 조회",
    "serialize_xcdr1": "직렬화 XCDR1", "deserialize_xcdr1": "역직렬화 XCDR1",
    "serialize_xcdr2": "직렬화 XCDR2", "deserialize_xcdr2": "역직렬화 XCDR2",
}
header = ["표본", "경로", "측정 항목", "단위", "XTypes"]
if vendors:
    header.extend(["Fast DDS", "Cyclone DDS", "시간비"])
print("|" + "|".join(header) + "|")
print("|---|---|---|---|" + "---:|" * (len(header)-4))


def emit(writer, name, phase, path="DynamicData"):
    if phase == "idl_to_type":
        path = "DynamicType"
    apis = {
        "DynamicType": ["xtypes_dynamic", "fastdds_dynamic", "cyclone_dynamic"],
        "Cyclone 등록": [None, None, "cyclone_dynamic"],
        "런타임 CDR": ["xtypes_body", None, "cyclone_runtime_body"],
        "Static": ["xtypes_generated", None, "cyclone_idlc"],
        "DynamicData": ["xtypes_dynamic", "fastdds_dynamic", None],
        "CDR 본문": ["xtypes_body", None, "cyclone_body"],
    }[path]
    unit, scale = ("ms", 1e6) if phase == "idl_to_type" else ("ns", 1)
    if name == "Block1048576" and phase != "idl_to_type":
        unit, scale = "µs", 1e3
    prefix = ["Block 1 MiB" if name == "Block1048576" else name, path, labels[phase], unit]
    numbers = [median(values[name, api, phase])/scale if api else None
               for api in (apis if vendors else apis[:1])]
    rendered = [f"{x:.4f}" if x is not None else "" for x in numbers]
    valid = [float(x) for x in rendered if x]
    cells = [f"**{x}**" if x and float(x)==min(valid) and min(valid)<max(valid)
             else x or "—" for x in rendered]
    if vendors and numbers[0] is None:
        rendered.append("")
        cells.append("—")
    elif vendors:
        ratio = numbers[0] / next(x for x in numbers[1:] if x is not None)
        rendered.append(f"{ratio:.4f}")
        cells.append(f"{ratio:.4f}×")
    writer.writerow(prefix + rendered)
    print("|" + "|".join(prefix + cells) + "|")


with open("access-comparison.csv", "w", encoding="utf-8-sig", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(header)
    block = "Block1048576"
    for phase in ["set_fields", "serialize_xcdr2", "deserialize_xcdr2"]:
        emit(writer, block, phase)
    if vendors:
        for phase in ["serialize_xcdr2", "deserialize_xcdr2"]:
            emit(writer, block, phase, "CDR 본문")
            emit(writer, block, phase, "런타임 CDR")
        emit(writer, block, "register_descriptor", "Cyclone 등록")
    for phase in ["idl_to_type", "serialize_xcdr1", "deserialize_xcdr1"]:
        emit(writer, block, phase)
    for root in roots:
        if root == block:
            continue
        emit(writer, root, "idl_to_type")
        if vendors:
            emit(writer, root, "register_descriptor", "Cyclone 등록")
        samples = ["TrackData0", "TrackData10", "TrackData100"] if root == "TrackData" else [root]
        for sample in samples:
            for phase in phases:
                emit(writer, sample, phase)
        if root in typed:
            for phase in ("set_fields", "get_fields"):
                emit(writer, root, phase, "Static")
