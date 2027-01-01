# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Validate every timed phase before publishing any comparisons."""
import csv
import os
import math
import sys
from statistics import median

if sys.argv[1:] not in (["local"], ["vendors"]):
    raise SystemExit("expected local or vendors")
vendors = sys.argv[1] == "vendors"
runs = int(os.getenv("XTYPES_TRIALS", "5")) if vendors else 1
typed = ["Record1", "Record8", "Record9", "Record32", "Record128", "GnssFix", "Imu6", "Battery12"]
batches = dict.fromkeys(["Telemetry"] + typed + ["Block64", "Block1024"], 32)
batches.update(Block65536=4, Block1048576=1)
if vendors and os.getenv("BENCH_UMAA")=="ON":
    batches.update(dict.fromkeys(["Shape1Final","Shape2Final","Shape3Final","Shape4Final","SparseReadings","OffsetReadings"],32))
    batches.update(dict.fromkeys(["UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType",
        "UMAA::SA::DateTimeStatus::DateTimeReportType",
        "UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType",
        "UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType"],16))
roots = list(batches) + ["TrackData"]
lengths = (0,1,10,37,100) if vendors and os.getenv("BENCH_UMAA")=="ON" else (0,10,100)
batches.update({f"TrackData{n}": 8 for n in lengths})
dynamic = ["xtypes_dynamic", "xtypes_modern"] + (["fastdds_dynamic"] if vendors else [])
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
                     for api in ("xtypes_body", "xtypes_modern_body", "cyclone_body", "cyclone_runtime_body")
                     for phase in ("serialize_xcdr2", "deserialize_xcdr2")})
if vendors and os.getenv("BENCH_UMAA")=="ON":
    expected.update({(name,api,"create_data"):101 for name in roots for api in dynamic})
    # static_report.py already checked all vendors, lengths and trial counts.
    # Independently match each dynamic CSV count against the recorded static one.
    reference = {}
    with open("static-0.csv", newline="") as source:
        for api, sample, version, length, _, _, _, calls in csv.reader(source):
            if api != "XTypes":
                continue
            name = sample.replace("TrackData-", "TrackData")
            key = name, int(version)
            if (key in reference or int(length) <= 0 or
                    int(calls) != max(101, min(100000, 64000000 // int(length)))):
                raise ValueError(("invalid repetition reference", key))
            reference[key] = int(calls)
    for key in expected:
        name, api, phase = key
        if phase in ("idl_to_type", "register_descriptor"):
            continue
        if name == "TrackData":
            name = "TrackData0"
        if "_xcdr" in phase:
            expected[key] = reference[name, int(phase[-1])]
        else:
            expected[key] = max(reference[name, 1], reference[name, 2])
values = {key: [] for key in expected}
unsupported = set()
for i in range(1, runs + 1):
    seen = set()
    excluded = set()
    with open(f"access-{i}.csv", newline="") as stream:
        for row in csv.DictReader(stream):
            key = row["sample"], row["api"], row["phase"]
            name, api, phase = key
            if phase.startswith("unsupported_"):
                allowed = {
                    ("fastdds_dynamic", "unsupported_type"): ["idl_to_type", "create_data", *phases],
                    ("fastdds_dynamic", "unsupported_fields"): phases,
                    ("cyclone_dynamic", "unsupported_type"): ["idl_to_type", "register_descriptor"],
                    ("cyclone_dynamic", "unsupported_registration"): ["register_descriptor"],
                }.get((api, phase))
                if (not vendors or os.getenv("BENCH_UMAA")!="ON" or not name.startswith("UMAA::")
                        or not allowed or row["samples"]!="0" or row["mean_ns"]!=""):
                    raise ValueError((i, row))
                missing = {(name, api, p) for p in allowed}
                if not missing <= expected.keys() or missing & excluded:
                    raise ValueError((i, row))
                excluded.update(missing)
                continue
            ns = float(row["mean_ns"])
            if (key in seen or expected.get(key) != int(row["samples"])
                    or not math.isfinite(ns) or ns <= 0):
                raise ValueError((i, row))
            seen.add(key)
            values[key].append(ns)
    if i == 1:
        unsupported = excluded
    if excluded != unsupported or seen != expected.keys() - excluded:
        raise ValueError((i, excluded ^ unsupported, (expected.keys() - excluded) ^ seen))


print("## 동적 타입 · DynamicType 및 DynamicData")
print(f"실행 {runs}회 평균값의 중앙값입니다. 가장 짧은 시간을 굵게 표시합니다.")
print("IDL → 타입은 공통 XTypes 파서와 각 구현의 타입 구성을 포함합니다. 파일 캐시 예열 후 측정합니다.")
print("DynamicData는 4바이트 헤더를 포함합니다. RTPS 후행 패딩과 네트워크 전송은 제외합니다.")
if vendors and os.getenv("BENCH_UMAA")=="ON":
    print("직렬화 출력 객체와 수신 객체는 재사용합니다. 내부 재할당과 새 출력 객체 비용은 tails.md에서 비교합니다.")
if vendors:
    if os.getenv("BENCH_UMAA")=="ON":
        print("UMAA의 지원 안 됨은 해당 구현의 API 또는 선행 단계 미지원으로 시간과 배율 계산에서 제외한 항목입니다.")
    print("Cyclone은 DynamicType과 등록만 비교합니다. 대응하는 DynamicData API가 없는 칸은 — 로 표시합니다.")
    print("1 MiB CDR 본문 행은 Cyclone 생성 기술자, 런타임 CDR 행은 동적 기술자를 사용합니다.")
    print("벤더 시간비는 각 XTypes 시간 ÷ Fast DDS 시간입니다. Fast DDS가 없는 CDR 본문·런타임 CDR 행에서는 Cyclone 시간을 사용합니다. — 는 미측정입니다.")
print("M/T는 Modern ÷ Traditional입니다. 1보다 작으면 Modern이 빠릅니다. 정적 필드 시험은 Python Traditional 생성 코드를 사용합니다.")
print("TrackData 타입 생성은 모든 이력 길이에 공통입니다. Static은 생성 필드 접근만 비교합니다.\n")
labels = {
    "create_data": "객체 생성",
    "register_descriptor": "등록·기술자 생성",
    "idl_to_type": "IDL → 타입", "set_fields": "필드 입력", "get_fields": "필드 조회",
    "serialize_xcdr1": "직렬화 XCDR1", "deserialize_xcdr1": "역직렬화 XCDR1",
    "serialize_xcdr2": "직렬화 XCDR2", "deserialize_xcdr2": "역직렬화 XCDR2",
}
header = ["표본", "경로", "측정 항목", "단위", "XTypes Traditional", "XTypes Modern", "XTypes 생성 필드(Traditional)"]
if vendors:
    header.extend(["Fast DDS", "Cyclone DDS"])
header.append("M/T")
if vendors:
    header.extend(["T/벤더", "M/벤더", "정적 필드/Cyclone"])
# Keep the CSV schema stable. Show only comparable columns in each table.
dynamic_columns = [0, 1, 2, 3, 4, 5] + ([7, 8, 9, 10, 11] if vendors else [7])
static_columns = [0, 2, 3, 6] + ([8, 12] if vendors else [])


def start_table(columns, text_columns):
    print("|" + "|".join(header[i] for i in columns) + "|")
    print("|" + "---|" * text_columns + "---:|" * (len(columns) - text_columns))


start_table(dynamic_columns, 4)


def emit(writer, name, phase, path="DynamicData"):
    if phase == "idl_to_type":
        path = "DynamicType"
    apis = {
        "DynamicType": ["xtypes_dynamic", "xtypes_modern", None, "fastdds_dynamic", "cyclone_dynamic"],
        "Cyclone 등록": [None, None, None, None, "cyclone_dynamic"],
        "런타임 CDR": ["xtypes_body", "xtypes_modern_body", None, None, "cyclone_runtime_body"],
        "Static": [None, None, "xtypes_generated", None, "cyclone_idlc"],
        "DynamicData": ["xtypes_dynamic", "xtypes_modern", None, "fastdds_dynamic", None],
        "CDR 본문": ["xtypes_body", "xtypes_modern_body", None, None, "cyclone_body"],
    }[path]
    unit, scale = ("ms", 1e6) if phase == "idl_to_type" else ("ns", 1)
    if name == "Block1048576" and phase != "idl_to_type":
        unit, scale = "µs", 1e3
    prefix = ["Block 1 MiB" if name == "Block1048576" else name, path, labels[phase], unit]
    numbers = [median(values[name, api, phase])/scale if api and (name, api, phase) not in unsupported else None
               for api in (apis if vendors else apis[:3])]
    rendered = [f"{x:.4f}" if x is not None else "" for x in numbers]
    valid = [float(x) for x in rendered if x]
    cells = [f"**{x}**" if x and float(x)==min(valid) and min(valid)<max(valid)
             else x or "—" for x in rendered]
    if vendors and name.startswith("UMAA::"):
        for index, api in enumerate(apis):
            if (name, api, phase) in unsupported or (path=="DynamicData" and index==4):
                cells[index] = rendered[index] = "지원 안 됨"
    def ratio(a, b):
        value = f"{a/b:.4f}" if a is not None and b is not None else ""
        rendered.append(value)
        cells.append(value+"×" if value else "—")

    ratio(numbers[1], numbers[0])
    if vendors:
        # Prefer Fast DDS in the type row. Cyclone has no matching DynamicData calls.
        for index in (0, 1):
            ratio(numbers[index], numbers[4] if path in ("런타임 CDR","CDR 본문") else numbers[3])
        ratio(numbers[2], numbers[4])
    writer.writerow(prefix + rendered)
    row = prefix + cells
    columns = static_columns if path == "Static" else dynamic_columns
    print("|" + "|".join(row[i] for i in columns) + "|")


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
    if vendors and os.getenv("BENCH_UMAA")=="ON":
        emit(writer,block,"create_data")
    for root in roots:
        if root == block:
            continue
        emit(writer, root, "idl_to_type")
        if vendors:
            emit(writer, root, "register_descriptor", "Cyclone 등록")
        if vendors and os.getenv("BENCH_UMAA")=="ON":
            emit(writer,root,"create_data")
        samples = [f"TrackData{n}" for n in lengths] if root == "TrackData" else [root]
        for sample in samples:
            for phase in phases:
                emit(writer, sample, phase)
    print("\n## 정적 타입 · 생성 코드 필드 접근\n")
    start_table(static_columns, 3)
    for root in typed:
        for phase in ("set_fields", "get_fields"):
            emit(writer, root, phase, "Static")
