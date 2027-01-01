# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Summarize one completed runner's existing UMAA CSVs, without changing its score."""
import argparse
from collections import Counter, defaultdict
import csv
from decimal import Decimal
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "benchmarks/vendors"))
from vendor_score import APIS

KEY = ("mode", "name", "xcdr", "phase")
COVERAGE = {"static": 174, "dynamic": 212, "typed": 16, "bare": 2}
MODES = {"static": "정적", "dynamic": "동적", "typed": "생성 필드", "bare": "본문"}
PHASES = {"idl_to_type": "타입 생성", "register_descriptor": "기술자 등록",
          "create_data": "객체 생성", "set_fields": "필드 입력", "get_fields": "필드 조회",
          "serialize": "직렬화", "deserialize": "역직렬화"}
COLUMNS = ("traditional", "modern", "fastdds", "cyclone", "cyclone_runtime")


def key(row):
    return tuple(row[k] for k in KEY)


def classify(smart, other):
    if smart is None or other is None:
        return "unavailable", "", ""
    delta = smart - other
    if abs(delta) <= 10 or abs(delta) * 10 <= other:
        result = "similar"
    else:
        result = "win" if delta < 0 else "loss"
    return result, delta, round(100 * delta / other, 6)


def read_rows(system):
    timings = defaultdict(dict)
    with open("comparison-times.csv", newline="", encoding="utf-8-sig") as stream:
        for row in csv.DictReader(stream):
            api, group = row["api"], timings[key(row)]
            if not api or api not in APIS[row["mode"]] or api in group:
                raise ValueError(f"unknown or duplicate measurement: {row}")
            values = tuple(Decimal(row[k]) for k in ("before_ns", "after_ns"))
            if any(not n.is_finite() or n <= 0 for n in values):
                raise ValueError(f"invalid measurement: {row}")
            group[api] = values

    rows = []
    with open("comparison-score.csv", newline="", encoding="utf-8-sig") as stream:
        for score in csv.DictReader(stream):
            values = timings.pop(key(score))
            traditional, modern, *external = APIS[score["mode"]]
            fast = next((api for api in external if api.lower().startswith("fast")), None)
            cyclone = [api for api in external if api.lower().startswith("cyclone")]
            apis = (traditional, modern, fast, *cyclone)
            if not set(values).issubset(apis):
                raise ValueError(f"unmapped vendor API in {score}")
            result = {"platform": system, **score}
            for i, col in enumerate(COLUMNS):
                api = apis[i] if i < len(apis) else None
                result[col + "_api"] = api if api in values else ""
                result[col + "_before_ns"], result[col + "_after_ns"] = values.get(api, ("", ""))

            def fastest(candidates, index=1):
                return min((values[api][index] for api in candidates if api in values), default=None)

            for index, field in enumerate(("before_win", "after_win")):
                smart = fastest((traditional, modern), index)
                rival = fastest(external, index)
                comparable = smart is not None and rival is not None
                if (int(score["comparable"]) != int(comparable) or
                        int(score[field]) != int(comparable and smart < rival)):
                    raise ValueError(f"inconsistent official score: {score}")
            result["smart_best_ns"] = smart
            for label, ref in (("best", rival), ("fastdds", fastest([fast])),
                               ("cyclone", fastest(cyclone))):
                result[label + "_reference_ns"] = ref
                outcome, delta, percent = classify(smart, ref)
                result[label + "_class"] = outcome
                result[label + "_delta_ns"] = delta
                result[label + "_delta_pct"] = percent
            rows.append(result)
    if timings or Counter(r["mode"] for r in rows) != COVERAGE:
        raise ValueError("expected matching UMAA timings and scores for 404 cases")
    return rows


def markdown(rows, system):
    n = len(rows)
    old = sum(int(row["before_win"]) for row in rows)
    new = sum(int(row["after_win"]) for row in rows)
    lines = [f"## {system} · 벤더 성능 비교", "",
             f"공식 승리 기준본 {old}/{n}, 후보 {new}/{n} ({new/n:.2%}). "
             "공식 점수는 동률과 비교 불가도 분모에 유지합니다.", "",
             "후보에서 측정된 SMART 최단 시간과 해당 외부 구현을 비교합니다. "
             "절대 차이 10ns 이내 또는 외부 구현 대비 10% 이내를 유사로 분류합니다.", "",
             "| 비교 대상 | 비교 가능 | 우위 | 유사 | 열세 | 비교 불가 |",
             "|---|---:|---:|---:|---:|---:|"]
    for title, vendor in (("외부 최단", "best"), ("Fast DDS", "fastdds"), ("Cyclone DDS", "cyclone")):
        counts = Counter(row[vendor + "_class"] for row in rows)
        lines.append(f"| {title} | {n-counts['unavailable']} | {counts['win']} | "
                     f"{counts['similar']} | {counts['loss']} | {counts['unavailable']} |")
    lines.extend(["", "### 후보 연산별 예시 · ns", "",
                  "Record128과 1 MiB 본문을 표시합니다. 직렬화·역직렬화는 XCDR2 기준입니다. "
                  "본문의 Cyclone 열은 생성 기술자와 런타임 기술자 중 최단 시간입니다.", "",
                  "| 경로 | 표본 | 연산 | Traditional | Modern | Fast DDS | Cyclone DDS |",
                  "|---|---|---|---:|---:|---:|---:|"])
    for mode in MODES:
        for phase in PHASES:
            for row in rows:
                if (row["mode"] != mode or row["phase"] != phase or row["xcdr"] not in ("0", "2")
                        or row["name"] != ("Block1048576" if mode == "bare" else "Record128")):
                    continue
                cells = [row[c + "_after_ns"] for c in COLUMNS[:3]] + [row["cyclone_reference_ns"]]
                times = " | ".join(f"{v:,.3f}" if v else "—" for v in cells)
                lines.append(f"| {MODES[mode]} | {row['name']} | {PHASES[phase]} | {times} |")
    lines += ["", f"— 표시는 해당 경로에 측정값이 없음을 뜻합니다. 전체 404행은 "
              f"`vendor-{system}.csv`에 보관합니다. 차이는 SMART 시간에서 외부 시간을 뺀 값입니다.", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("system", choices=("Linux", "Windows"))
    system = parser.parse_args().system
    rows = read_rows(system)
    with open(f"vendor-{system}.csv", "w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    from vendor_precision import write_precision
    report = markdown(rows, system) + "\n" + write_precision(Path.cwd())
    Path(f"vendor-{system}.md").write_text(report, encoding="utf-8")
    sys.stdout.reconfigure(encoding="utf-8")
    print(report, end="")


if __name__ == "__main__":
    main()
