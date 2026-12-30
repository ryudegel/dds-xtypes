"""Count each measured operation once, including vendor-only operations."""
import csv
from collections import defaultdict
from math import isfinite, inf

# Traditional and Modern compete against every available external implementation.
APIS = {
    "static": ("Traditional", "XTypes", "FastDDS", "Cyclone"),
    "dynamic": ("xtypes_dynamic", "xtypes_modern", "fastdds_dynamic", "cyclone_dynamic"),
    "typed": ("xtypes_generated", None, "cyclone_idlc"),
    "bare": ("xtypes_body", "xtypes_modern_body", "cyclone_body", "cyclone_runtime_body"),
}


def score(source, dest):
    groups = defaultdict(dict)
    for row in csv.DictReader(source):
        key = tuple(row[k] for k in ("mode", "name", "xcdr", "phase"))
        api = row["api"]
        pair = tuple(float(row[col]) for col in ("before_ns", "after_ns"))
        if (api not in APIS[key[0]] or api in groups[key]
                or not all(isfinite(x) and x > 0 for x in pair)):
            raise ValueError((key, api, pair))
        groups[key][api] = pair
    if not groups:
        raise ValueError("missing vendor measurements")

    writer = csv.writer(dest)
    writer.writerow("mode name xcdr phase before_win after_win traditional_win modern_win comparable".split())
    rows = []
    for key, times in sorted(groups.items()):
        traditional, modern, *others = APIS[key[0]]
        t, m = (times.get(k, (inf, inf)) for k in (traditional, modern))
        flags = []
        for i in (0, 1):
            rival = min((times[k][i] for k in others if k in times), default=inf)
            comparable = isfinite(min(t[i], m[i])) and isfinite(rival)
            flags.append(int(comparable and min(t[i], m[i]) < rival))
        flags.extend((int(comparable and t[1] < rival), int(comparable and m[1] < rival), int(comparable)))
        writer.writerow([*key, *flags])
        rows.append((key[0], flags))
    print("\n### 전체 성능 시험 70% 기준\n")
    print("표본·경로·XCDR·연산별로 한 번 셉니다. 두 매핑 중 빠른 값이 측정된 모든 외부 구현보다 "
          "짧아야 우수합니다. 동률과 비교 불가는 분모에만 포함합니다. P50·P99와 할당은 별도 진단입니다.\n")
    print("|경로|전체|비교 불가|이전 우수|현재 우수|Traditional 우수|Modern 우수|현재 비율|")
    print("|---|---:|---:|---:|---:|---:|---:|---:|")
    for mode in [*APIS, "전체"]:
        selected = [flags for name, flags in rows if mode in (name, "전체")]
        n = len(selected)
        if n:
            old, new, tw, mw, valid = map(sum, zip(*selected))
            print(f"|{mode}|{n}|{n-valid}|{old}|{new}|{tw}|{mw}|{new/n:.2%}|")
    goal = (7 * n + 9) // 10
    print(f"\n목표 {goal}/{n}건, 추가 필요 {max(0,goal-new)}건. 회귀 경고는 별도로 검토합니다.")


if __name__ == "__main__":
    with open("comparison-times.csv", newline="") as source, open("comparison-score.csv", "w", newline="") as dest:
        score(source, dest)
