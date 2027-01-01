# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Surface regressions independently of wins, including XCDR1 and type creation."""
import csv
from collections import defaultdict
from pathlib import Path
from statistics import median


def review(trials, output):
    apis = {"Traditional", "XTypes", "xtypes_dynamic", "xtypes_modern",
            "xtypes_body", "xtypes_modern_body", "xtypes_generated"}
    pairs = defaultdict(list)
    for row in csv.DictReader(trials):
        if row["api"] in apis:
            key = tuple(row[k] for k in ("mode", "name", "xcdr", "phase", "api"))
            pairs[key].append((float(row["before_ns"]), float(row["after_ns"])))
    if not pairs:
        raise ValueError("missing XTypes measurements")
    writer = csv.writer(output)
    writer.writerow("mode name xcdr phase api before_ns after_ns increase_pct slower trials repeated".split())
    alerts = []
    total = 0
    for key, values in sorted(pairs.items()):
        old, new = map(median, zip(*values))
        if new <= old:
            continue
        total += 1
        slower = sum(y > x for x, y in values)
        change = new / old - 1
        repeated = change >= .05 and slower * 5 >= len(values) * 4
        writer.writerow([*key, old, new, change * 100, slower, len(values), int(repeated)])
        if repeated:
            alerts.append((change, key, slower, len(values)))
    print("\n### 기존 성능 저하 검토 · XTypes 전체 측정 경로\n")
    print(f"중앙값 증가 {total}/{len(pairs)}건은 comparison-regressions.csv에 기록했습니다. "
          f"5% 이상 증가하고 80% 이상 회차에서 느린 항목은 {len(alerts)}건입니다. "
          "다른 항목의 단축으로 상쇄하지 않습니다. 원인 확인 전에는 구조적 비용으로 간주하지 않습니다.")
    for change, (mode, name, version, phase, api), slower, count in sorted(alerts, reverse=True):
        print(f"- {mode} {api} {name} {phase} XCDR {version if version != '0' else '해당 없음'} "
              f"+{change:.1%} ({slower}/{count})")
    return len(alerts)


if __name__ == "__main__":
    with Path("comparison-trials.csv").open() as source, Path("comparison-regressions.csv").open("w", newline="") as dest:
        review(source, dest)
