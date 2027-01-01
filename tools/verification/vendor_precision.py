# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Report within-run timing precision separately from median-based vendor scores."""
from collections import defaultdict
import csv
import math
import os
from pathlib import Path
from statistics import mean, median, stdev

KEY = ("mode", "name", "xcdr", "phase", "api")
# Student t quantile at 0.975 with n - 1 degrees of freedom, keyed by paired runs.
T975 = {16: 2.131449545559776, 80: 1.9904502102301285}
PHASES = {"idl_to_type": "타입 생성", "register_descriptor": "기술자 등록",
          "create_data": "객체 생성", "set_fields": "필드 입력", "get_fields": "필드 조회",
          "serialize": "직렬화", "deserialize": "역직렬화"}


def read_counts(folder):
    # The static/access validators checked every trial. Cross-check the two
    # sides here and attach their per-API workload to the precision report.
    result = {}
    with (folder / "static-0.csv").open(newline="") as stream:
        for api, name, version, _, _, _, _, calls in csv.reader(stream):
            for phase in ("set_fields", "serialize", "deserialize"):
                result["static", name, version, phase, api] = int(calls)
    with (folder / "access-1.csv").open(newline="") as stream:
        for row in csv.DictReader(stream):
            api = row["api"]
            if row["phase"].startswith("unsupported_"):
                continue
            phase, _, version = row["phase"].partition("_xcdr")
            mode = "bare" if api.endswith("_body") else "dynamic"
            if api in ("xtypes_generated", "cyclone_idlc"):
                mode = "typed"
            result[mode, row["sample"], version or "0", phase, api] = int(row["samples"])
    return result


def write_precision(folder):
    """Write both sides of every measured API and return the job summary."""
    folder = Path(folder)
    groups = defaultdict(dict)
    with (folder / "comparison-trials.csv").open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            key = tuple(row[k] for k in KEY)
            trial = int(row["trial"])
            values = tuple(float(row[k]) for k in ("before_ns", "after_ns"))
            if (not all(key) or trial in groups[key]
                    or any(not math.isfinite(x) or x <= 0 for x in values)):
                raise ValueError(f"invalid or duplicate precision measurement: {key}, trial {trial}")
            groups[key][trial] = values
    if not groups:
        raise ValueError("no timing trials")
    n = int(os.environ.get("XTYPES_TRIALS", len(next(iter(groups.values())))))
    expected = set(range(1, n + 1)) if n in T975 else set()
    if not expected or any(trials.keys() != expected for trials in groups.values()):
        raise ValueError(f"expected complete 1..{n} trials per API for a 16 or 80 pair run")
    timings = folder / "comparison-times.csv"
    if timings.exists():
        with timings.open(encoding="utf-8-sig", newline="") as stream:
            keys = [tuple(row[k] for k in KEY) for row in csv.DictReader(stream)]
        if len(keys) != len(groups) or set(keys) != groups.keys():
            raise ValueError("trial coverage differs from the official timing rows")

    calls = {}
    if n == 80:
        calls = read_counts(folder)
        if (calls.keys() != groups.keys() or calls != read_counts(folder / "paired")
                or any(x <= 0 for x in calls.values())):
            raise ValueError("missing or mismatched baseline and candidate workloads")
    counts = defaultdict(lambda: [0, 0, 0])
    with (folder / "vendor-precision.csv").open("w", encoding="utf-8", newline="") as stream, \
            (folder / "vendor-precision-review.csv").open("w", encoding="utf-8", newline="") as review:
        flagged = csv.writer(review)
        flagged.writerow([*KEY, "side", "ci95_half_pct", "first_half_mean_ns",
                          "second_half_mean_ns", "shift_pct"])
        writer = csv.writer(stream)
        writer.writerow([*KEY, "side", "trials", "mean_ns", "median_ns", "sample_stdev_ns",
                         "ci95_half_ns", "ci95_half_pct", "within_5pct", "calls_per_trial", "timed_calls"])
        for key, trials in sorted(groups.items()):
            phase = key[3]
            counts[phase][2] += 1
            for i, side in enumerate(("before", "after")):
                samples = [trials[j][i] for j in range(1, n + 1)]
                avg, sd = mean(samples), stdev(samples)
                half = T975[n] * sd / math.sqrt(n)
                relative = 100 * half / avg
                passed = int(relative <= 5)
                counts[phase][i] += passed
                writer.writerow([*key, side, n, avg, median(samples), sd, half, relative, passed,
                                 calls.get(key, ""), n * calls[key] if calls else ""])
                if not passed:
                    first, second = mean(samples[:n//2]), mean(samples[n//2:])
                    flagged.writerow([*key, side, relative, first, second, 100 * (second/first - 1)])

    lines = [f"### 회차별 평균의 정밀도 · {n}쌍", "",
             "각 API의 회차별 평균이 서로 독립이라는 가정 아래 95% t 신뢰구간의 반폭이 "
             "평균의 5% 이내인 건수를 표시합니다. 미달 항목도 공식 점수에 그대로 반영합니다.", "",
             "| 연산 | 측정 항목 | 기준본 충족 | 후보 충족 | 후보 미달 |",
             "|---|---:|---:|---:|---:|"]
    total = [sum(col) for col in zip(*counts.values())]
    for phase, (before, after, size) in [*sorted(counts.items()), ("전체", total)]:
        lines.append(f"| {PHASES.get(phase, phase)} | {size} | {before} ({before/size:.1%}) "
                     f"| {after} ({after/size:.1%}) | {size-after} |")
    lines += ["", "정밀도 미달 항목은 `vendor-precision-review.csv`에서 전반과 후반의 평균을 대조합니다.",
              "기준본과 후보의 평균·중앙값·표준편차·구간 반폭은 "
              "`vendor-precision.csv`에 기록합니다. 러너 간 편차와 P99는 별도로 검토합니다.", ""]
    return "\n".join(lines)
