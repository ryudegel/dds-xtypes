# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check every process and byte comparison before reporting medians in ns."""
import csv
import os
import math
from pathlib import Path
from statistics import median

vendors = ("Traditional", "XTypes", "FastDDS", "Cyclone")
samples = ["Block64","Block1024","Block65536","Block1048576","TrackData-0","TrackData-10","TrackData-100"]
if os.getenv("BENCH_UMAA")=="ON":
    from static_cases import EXTRA, expected_body
    samples.extend(EXTRA)
    samples.extend(["Shape1Final","Shape2Final","Shape3Final","Shape4Final","SparseReadings","OffsetReadings","TrackData-1","TrackData-37"])
    samples.extend(["UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType",
        "UMAA::SA::DateTimeStatus::DateTimeReportType",
        "UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType",
        "UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType"])
runs = int(os.getenv("XTYPES_TRIALS", "5"))
rows = {}
for run in range(runs):
    with open(f"static-{run}.csv") as f:
        for vendor, name, version, length, *values in csv.reader(f):
            key = (run,vendor,name,int(version))
            if os.getenv("BENCH_UMAA")=="ON":
                # Validate actual repetitions from every vendor and every trial.
                if (len(values)!=4 or int(length)<=0 or
                        int(values.pop())!=max(101,min(100000,64000000//int(length)))):
                    raise ValueError(("static iteration count",key))
            data = list(map(float,values))
            if key in rows or len(data)!=3 or not all(math.isfinite(x) and x>0 for x in data):
                raise ValueError(key)
            rows[key] = int(length),data
if len(rows)!=runs*(len(vendors)*2*len(samples)-sum(n.startswith("UMAA::") for n in samples)):
    raise ValueError("incomplete matrix")
print("## 정적 타입 · 생성 코드 입력 / 직렬화 / 역직렬화\n")
print("| XCDR | Sample | Bytes | XTypes Traditional (ns) | XTypes Modern (ns) | Fast DDS-Gen (ns) | Cyclone DDS (ns) |")
print("|---|---|---:|---:|---:|---:|---:|")
for version in (1,2):
    for name in samples:
        reference = expected_body(name, version) if os.getenv("BENCH_UMAA")=="ON" and name in EXTRA else None
        cells = []
        for vendor in vendors:
            if vendor=="Cyclone" and version==1 and name.startswith("UMAA::"):
                cells.append("지원 안 됨 (XCDR2만 지원)")
                continue
            label = name.replace(":", "_") if os.name == "nt" else name
            body = Path(f"{vendor}-{label}-{version}.bin").read_bytes()
            if reference is None:
                reference = body
            if body!=reference:
                raise ValueError((name,version,vendor,"payload mismatch"))
            trials = [rows[i,vendor,name,version] for i in range(runs)]
            if not body or any(n!=len(body) for n,_ in trials):
                raise ValueError(name)
            cells.append(" / ".join(f"{median(col):.2f}" for col in zip(*(v for _,v in trials))))
        print(f"| {version} | {name} | {len(reference)} | "+" | ".join(cells)+" |")
if os.getenv("BENCH_UMAA")=="ON":
    print("\nUMAA 네 토픽은 원본 선언의 별칭을 풀고 APPENDABLE을 명시했습니다. Cyclone의 중첩 APPENDABLE은 XCDR2만 비교합니다. Cyclone은 idlc 생성 구조체와 CDR stream 경로입니다.")
if os.getenv("BENCH_UMAA")=="ON":
    print("\n직렬화는 새 버퍼, 역직렬화는 수신 객체 재사용. 동일 정책별 비교는 tails.md 참조.")
print(f"\nField input / serialize / deserialize. Median of {runs} process means. Bare LE, no DDS transport.")
