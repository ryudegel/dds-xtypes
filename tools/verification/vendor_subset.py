# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Validate selected paired trials independently of the official 404-case release score."""
from collections import Counter, defaultdict
import csv
from decimal import Decimal, InvalidOperation
import os
from statistics import median

from vendor_platform_report import APIS, COLUMNS, classify
from static_cases import EXTRA, WIDTHS, expected_body

STATIC_OPS = ("set_fields", "serialize", "deserialize")
UNSUPPORTED = {
    ("fastdds_dynamic", "unsupported_type"): ("idl_to_type", "create_data", *STATIC_OPS),
    ("fastdds_dynamic", "unsupported_fields"): STATIC_OPS,
    ("cyclone_dynamic", "unsupported_type"): ("idl_to_type", "register_descriptor"),
    ("cyclone_dynamic", "unsupported_registration"): ("register_descriptor",),
}


def static_apis(label, version):
    # Cyclone's pinned stream implementation requires XCDR2 for nested APPENDABLE.
    return APIS["static"][:-1] if version == 1 and label.startswith("UMAA::") else APIS["static"]


def check_bodies(root, labels, sizes):
    for label in labels:
        stem = label.replace(":", "_") if os.name == "nt" else label
        for v in (1, 2):
            reference = expected_body(label, v) if label in EXTRA else None
            for folder in (root, root / "paired"):
                for api in static_apis(label, v):
                    path = folder / f"{api}-{stem}-{v}.bin"
                    body = path.read_bytes()
                    if reference is None:
                        reference = body
                    if not body or len(body) != sizes[label, v] or body != reference:
                        raise ValueError(f"wire bytes or size differ: {path}")


def expected_calls(plan, mode):
    """Enumerate the independent coverage contract, including root-only TrackData setup."""
    expected = {}
    for (label, v), (_, fields, _, tx, rx, _) in plan.items():
        if mode != "dynamic" and label != "TrackData":
            for api in static_apis(label, v):
                for phase, calls in zip(STATIC_OPS, (fields, tx, rx)):
                    expected["static", label, v, phase, api] = calls
        if mode == "static" or label == "PositionData":
            continue
        name = label.replace("TrackData-", "TrackData")
        _, set_count, get_count, _, _, create = map(max, zip(plan[label, 1], plan[label, 2]))
        if v == 1 and (not label.startswith("TrackData-") or label == "TrackData-0"):
            sample = "TrackData" if label == "TrackData-0" else name
            for api in APIS["dynamic"]:
                expected["dynamic", sample, 0, "idl_to_type", api] = 11
                if api != "cyclone_dynamic":
                    expected["dynamic", sample, 0, "create_data", api] = create
            expected["dynamic", sample, 0, "register_descriptor", "cyclone_dynamic"] = 1
        if label == "TrackData":  # auxiliary root, no timed fields/codec for length 0
            continue
        if v == 1 and name in WIDTHS:
            for api in ("xtypes_generated", "cyclone_idlc"):
                expected["typed", name, 0, "set_fields", api] = set_count
                expected["typed", name, 0, "get_fields", api] = get_count
        for api in APIS["dynamic"][:3]:
            if v == 1:
                expected["dynamic", name, 0, "set_fields", api] = set_count
            expected["dynamic", name, v, "serialize", api] = tx
            expected["dynamic", name, v, "deserialize", api] = rx
        if name == "Block1048576" and v == 2:
            for api in APIS["bare"]:
                expected["bare", name, v, "serialize", api] = tx
                expected["bare", name, v, "deserialize", api] = rx
    return expected


def nanoseconds(text):
    try:
        return Decimal(text)
    except InvalidOperation as exc:
        raise ValueError(f"invalid numeric measurement {text!r}") from exc


def trial(folder, i, mode, plan, expected):
    seen, excluded = {}, set()

    def put(key, calls, ns):
        value = nanoseconds(ns)
        if (key in seen or expected.get(key) != int(calls)
                or not value.is_finite() or value <= 0):
            raise ValueError((folder, i, key, calls, ns))
        seen[key] = value

    if mode != "dynamic":
        with (folder / f"static-{i}.csv").open(newline="") as stream:
            for api, name, ver, size, *fields in csv.reader(stream):
                v = int(ver)
                if len(fields) != 6 or int(size) != plan.get((name, v), (None,))[0]:
                    raise ValueError(("invalid static row", name, ver, size))
                for op, ns, calls in zip(STATIC_OPS, fields[:3], fields[3:]):
                    put(("static", name, v, op, api), calls, ns)
    if mode != "static":
        with (folder / f"access-{i+1}.csv").open(newline="") as stream:
            reader = csv.reader(stream)
            if next(reader, None) != "sample api phase samples mean_ns".split():
                raise ValueError("invalid access header")
            for name, api, phase, calls, ns in reader:
                if phase.startswith("unsupported_"):
                    phases = UNSUPPORTED.get((api, phase), ())
                    missing = {k for k in expected if k[1] == name and k[4] == api and k[3] in phases}
                    if (not name.startswith("UMAA::") or calls != "0" or ns or not missing
                            or excluded & missing):
                        raise ValueError(("invalid exclusion", name, api, phase))
                    excluded.update(missing)
                    continue
                op, suffix, ver = phase.partition("_xcdr")
                if suffix and ver not in ("1", "2"):
                    raise ValueError(("unexpected phase", name, api, phase))
                kind = "bare" if api.endswith("_body") else "dynamic"
                if api in APIS["typed"]:
                    kind = "typed"
                put((kind, name, int(ver or 0), op, api), calls, ns)
    diff = (expected.keys() - excluded) ^ seen.keys()
    if diff:
        raise ValueError(("missing or extra timings", folder, i, sorted(diff)[:5]))
    return seen


def tails(folder, keys, trials, allocations):
    expected = set()
    for mode, name, v, op, api in keys:
        if mode != "typed" and op in STATIC_OPS:
            expected.add((mode, name, api, str(v), op, "reuse"))
            if op == "serialize" and mode != "bare":
                expected.add((mode, name, api, str(v), op, "fresh"))

    def read(path, width, runs):
        rows = defaultdict(list)
        with path.open(newline="") as stream:
            for row in csv.reader(stream):
                values = list(map(nanoseconds, row[6:]))
                if (len(values) != width or any(not x.is_finite() or x < 0 for x in values)
                        or values[-1] < values[0]):
                    raise ValueError((path, row))
                rows[tuple(row[:6])].append(values)
        if rows.keys() != expected or any(len(group) != runs for group in rows.values()):
            raise ValueError(f"incomplete or duplicate diagnostics: {path}")
        return rows

    probes = read(folder / "probes.csv", 2, trials)
    alloc = read(folder / "allocations.csv", 1, 1) if allocations else None
    with (folder / "tails.csv").open("w", newline="") as stream:
        out = csv.writer(stream)
        out.writerow("kind sample api xcdr phase buffer p50_ns p99_ns alloc_calls".split())
        for key in sorted(expected):
            out.writerow([*key, *map(median, zip(*probes[key])), alloc[key][0][0] if alloc else ""])


def summarize(root, plan, mode, trials, platform):
    expected = expected_calls(plan, mode)
    if not expected or trials < 1 or mode not in ("both", "static", "dynamic"):
        raise ValueError("no diagnostic cases or trials")
    folders = (root / "paired", root)
    allocations = any((folder / "allocations.csv").exists() for folder in folders)
    if platform == "Linux":
        allocations = True
    measurements = []
    for folder in folders:
        groups = defaultdict(list)
        for i in range(trials):
            values = trial(folder, i, mode, plan, expected)
            if ((i and groups.keys() != values.keys()) or
                    (measurements and measurements[0].keys() != values.keys())):
                raise ValueError("different API coverage across paired trials")
            for key, value in values.items():
                groups[key].append(value)
        tails(folder, groups, trials, allocations)
        measurements.append(groups)

    rows = []
    for key in sorted({k[:4] for k in expected}):
        kind, name, version, phase = key
        t, m, *external = APIS[kind]
        fast = next((api for api in external if api.lower().startswith("fast")), None)
        cyclone = [api for api in external if api.lower().startswith("cyclone")]
        row = dict(platform=platform, mode=kind, name=name, xcdr=version, phase=phase, trials=trials)
        columns = dict(zip(COLUMNS, (t, m, fast, *cyclone)))
        for col in COLUMNS:
            api = columns.get(col)
            k = (*key, api)
            row[col + "_api"] = api if k in measurements[0] else ""
            row[col + "_calls_per_trial"] = expected[k] if k in measurements[0] else ""
            for side, group in zip(("before", "after"), measurements):
                values = group.get(k, [])
                mid = median(values) if values else ""
                row[f"{col}_{side}_ns"] = mid
                row[f"{col}_{side}_mad_ns"] = median(abs(x-mid) for x in values) if len(values) > 1 else ""

        def best(*columns):
            return min((row[c + "_after_ns"] for c in columns if row[c + "_api"]), default=None)

        smart = row["smart_best_ns"] = best("traditional", "modern")
        for vendor, ref in (("fastdds", best("fastdds")), ("cyclone", best("cyclone", "cyclone_runtime")),
                            ("best", best("fastdds", "cyclone", "cyclone_runtime"))):
            row[vendor + "_reference_ns"] = ref
            result, delta, pct = classify(smart, ref)
            row[vendor + "_class"] = result
            row[vendor + "_delta_ns"] = delta
            row[vendor + "_delta_pct"] = pct
        rows.append(row)
    with (root / f"vendor-{platform}.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    lines = [f"## {platform} · 개발용 벤더 비교 · {trials}쌍", "",
             f"선택한 연산 {len(rows)}건의 진단 결과입니다. 공식 릴리스 점수에 합산하지 않습니다. "
             "후보의 SMART 최단 시간과 외부 구현의 차이가 10ns 이내 또는 외부 대비 10% 이내이면 유사입니다.", "",
             "| 비교 대상 | 우위 | 유사 | 열세 | 비교 불가 |", "|---|---:|---:|---:|---:|"]
    for label, vendor in (("외부 최단", "best"), ("Fast DDS", "fastdds"), ("Cyclone DDS", "cyclone")):
        counts = Counter(row[vendor + "_class"] for row in rows)
        lines.append(f"| {label} | {counts['win']} | {counts['similar']} | {counts['loss']} | {counts['unavailable']} |")
    lines += ["", f"`vendor-{platform}.csv`에 구현별 회차당 호출 수, 기준본과 후보의 중앙값 및 "
              "중앙절대편차(MAD, 2쌍 이상)를 기록했습니다. 미측정 값은 비워 두었습니다.", ""]
    return "\n".join(lines)
