# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Expand one public benchmark command into a common, checked per-wire-size plan."""
import argparse
import os
from pathlib import Path
import re
import shlex
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "benchmarks/vendors"))
from static_cases import EXTRA, WIDTHS, expected_body
from vendor_subset import expected_calls

PROFILES = {"quick": 8, "standard": 16, "extended": 40, "release": 80}
TRIAL_CAPS = {"standard": 10_000, "extended": 30_000}
OPERATIONS = ("set", "get", "serialize", "deserialize", "create")


def catalog():
    """Static body octets, without DDS encapsulation. The C++ codecs verify these."""
    sizes = {name: tuple(len(expected_body(name, v)) for v in (1, 2)) for name in EXTRA}
    sizes.update({f"Block{n}": (n, n) for n in (64, 1024, 65536, 1048576)})
    sizes.update({f"Shape{i}Final": (n, n) for i, n in enumerate((20, 24, 24, 20), 1)})
    sizes.update({"SparseReadings": (16, 16), "OffsetReadings": (16, 16)})
    sizes.update({f"TrackData-{n}": (84 + 24*n, 84 + 20*n) for n in (0, 1, 10, 37, 100)})
    sizes.update({
        "UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType": (52, 64),
        "UMAA::SA::DateTimeStatus::DateTimeReportType": (44, 56),
        "UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType": (52, 60),
        "UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType": (60, 72),
    })
    return sizes


SIZES = catalog()


def number(s, limit=100_000_000):
    if not re.fullmatch(r"[1-9][0-9]{0,8}", s) or int(s) > limit:
        raise ValueError(f"expected integer in 1..{limit}: {s!r}")
    return int(s)


def canonical(label):
    return re.sub(r"^TrackData([0-9]+)$", r"TrackData-\1", label.strip())


def select(types, mode):
    labels = set()
    if types == ["all"]:
        labels.update(SIZES)
        if mode == "dynamic":
            labels.remove("PositionData")
        return labels
    for value in types:
        for item in value.split(","):
            label = canonical(item)
            if label == "TrackData":
                tracks = {k for k in SIZES if k.startswith("TrackData-")}
                if tracks & labels:
                    raise ValueError("duplicate TrackData selection")
                labels.update(tracks)
            elif label not in SIZES or label in labels:
                raise ValueError(f"unknown or duplicate type: {label!r} (see --list-types)")
            elif label == "PositionData" and mode == "dynamic":
                raise ValueError("PositionData is static only")
            else:
                labels.add(label)
    return labels


def rules_for(items):
    rules = []
    for item in items:
        m = re.fullmatch(r"(\d+)(?:-(\d+))?(?::(set|get|serialize|deserialize|create))?=(\d+)", item)
        if not m:
            raise ValueError(f"expected BYTES[-BYTES][:OP]=COUNT: {item!r}")
        a, b, phase, count = m.groups()
        low, high = number(a, 1048576), number(b or a, 1048576)
        if low > high or any(op == phase and x <= high and low <= y for x, y, op, _ in rules):
            raise ValueError(f"reversed or overlapping size rule: {item}")
        rules.append((low, high, phase, number(count)))
    return rules


def supports(name, op, mode):
    if op == "get":
        return mode != "static" and name in WIDTHS
    if op == "create":
        return (mode != "static" and name != "PositionData" and
                (not name.startswith("TrackData-") or name == "TrackData-0"))
    # The auxiliary TrackData row only supplies a creation count.
    return name != "TrackData" or op is None


def type_rules(items, labels, mode):
    rules = {name: {} for name in labels}
    for item in items:
        target, _, count = item.partition("=")
        # A scoped IDL name may already contain several "::" separators.
        name, _, op = target.rpartition(":")
        if op not in OPERATIONS:
            name, op = target, None
        name = canonical(name)
        if name == "TrackData":
            matches = {k for k in labels if k == "TrackData" or k.startswith("TrackData-")}
        else:
            matches = labels & {name}
        matches = {k for k in matches if supports(k, op, mode)}
        if not matches:
            raise ValueError(f"unselected type or unsupported operation: {target!r}")
        for k in matches:
            if op in rules[k]:
                raise ValueError(f"duplicate type rule: {item!r}")
            rules[k][op] = number(count)
    return rules


def row(size, args, rules, by_type):
    # Quick is a coverage smoke test. Retain the balanced 8-pair order, full
    # type set and probes, but bound timed work per API and wire size.
    default = (min(256, max(8, 65536 // size)) if args.profile == "quick"
               else min(100000, max(101, 64000000 // size)))
    # Very short field access can take less than a Windows clock tick.
    # Apply the same byte budget to every type, implementation and platform.
    fields = min(4096, max(8, 131072 // size)) if args.profile == "quick" else default
    by_size = {op: n for low, high, op, n in rules if low <= size <= high}

    def calls(op):
        fallback = args.calls or (fields if op in ("set", "get") else default)
        requested = (by_type.get(op) or by_type.get(None) or by_size.get(op) or
                     by_size.get(None) or getattr(args, op) or fallback)
        # Apply the profile maximum even to per-type and per-operation overrides.
        return min(requested, TRIAL_CAPS.get(args.profile, requested))

    return (size, *map(calls, OPERATIONS))


def expand(args):
    args.trials = args.trials or PROFILES[args.profile]
    labels = select(args.types or ["all"], args.mode)
    rules = rules_for(args.size)
    sizes = {name: SIZES[name] for name in sorted(labels)}
    # DynamicData creation precedes filling history. A TrackData subset still
    # needs the root's empty-history reference without timing the extra variant.
    if args.mode != "static" and "TrackData-0" not in labels and any(
            name.startswith("TrackData-") for name in labels):
        sizes["TrackData"] = SIZES["TrackData-0"]
    by_type = type_rules(args.type_calls, sizes.keys(), args.mode)
    for op in OPERATIONS:
        if getattr(args, op) and not any(supports(k, op, args.mode) for k in sizes):
            raise ValueError(f"--{op} does not apply to the selected benchmark")
    for low, high, op, _ in rules:
        if not any(supports(name, op, args.mode) and any(low <= n <= high for n in pair)
                   for name, pair in sizes.items()):
            raise ValueError(f"size rule does not match selected operations: {low}-{high} {op or 'all'}")
    args.official = (args.profile == "release" and args.trials == 80 and
                     args.mode == "both" and labels == SIZES.keys() and not rules
                     and not args.type_calls and not args.calls and not any(getattr(args, op) for op in OPERATIONS))
    return {(name, v): row(size, args, rules, by_type[name])
            for name, pair in sizes.items() for v, size in enumerate(pair, 1)}


def preview(args, plan):
    """Show the same effective operations and call counts the CSV validator expects."""
    phases = {}
    for key, calls in expected_calls(plan, args.mode).items():
        phases.setdefault(key[:4], set()).add(calls)
    lines = [f"{args.trials} paired repetitions. Counts per supported API, excluding warm-up and probes.",
             "mode type xcdr bytes operation per_trial per_side both_sides"]
    for (mode, name, version, phase), counts in sorted(phases.items()):
        if len(counts) != 1:
            raise ValueError(f"inconsistent call counts for {mode} {name} {phase}")
        calls, = counts
        ref = "TrackData-0" if name == "TrackData" else canonical(name)
        sizes = SIZES[ref]
        size = str(sizes[version-1]) if version else "/".join(map(str, dict.fromkeys(sizes)))
        total = calls * args.trials
        lines.append(f"{mode} {name} {version or '-'} {size} {phase} {calls} {total} {2 * total}")
    return "\n".join(lines)


def encode(plan):
    return "".join(" ".join(map(str, (*k, *v))) + "\n" for k, v in sorted(plan.items()))


class Once(argparse.Action):
    def __call__(self, parser, namespace, values, option_string=None):
        if getattr(namespace, self.dest) is not None:
            parser.error(f"duplicate option: {option_string}")
        setattr(namespace, self.dest, values)


def parse(argv, ci=False):
    p = argparse.ArgumentParser(allow_abbrev=False, add_help=not ci,
        description="Run the already built paired UMAA benchmarks. Standard and Extended cap calls per operation at 10000 and 30000, including overrides. Only the unchanged release plan is official.")
    if not ci:
        p.add_argument("--profile", choices=PROFILES, type=str.lower, action=Once)
        p.add_argument("--list-types", action="store_true")
        p.add_argument("--dry-run", action="store_true", help="show workload without running executables")
        p.add_argument("--bundle", type=Path, action=Once, help="verified vendor build archive or directory")
        p.add_argument("--output", type=Path, action=Once, help="new directory for raw files and reports")
    p.add_argument("--mode", choices=("static", "dynamic", "both"), action=Once)
    p.add_argument("--type", "--types", dest="types", action="append", help="comma list or repeat the option")
    p.add_argument("--trials", "--repeat", type=lambda s: number(s, 1000), action=Once,
                   help="paired repetitions (1..1000)")
    p.add_argument("--calls", type=number, action=Once, help="default calls per timed operation")
    for op in OPERATIONS:
        names = ["--" + op] + (["--input"] if op == "set" else [])
        p.add_argument(*names, dest=op, type=number, action=Once, help="measured calls per trial")
    p.add_argument("--size", action="append", default=[], metavar="LOW[-HIGH][:OP]=COUNT",
                   help="inclusive body byte range; repeat for separate sizes and operations")
    p.add_argument("--type-calls", action="append", default=[], metavar="TYPE[:OP]=COUNT",
                   help="override size and phase defaults for one selected type")
    if ci:
        argv = shlex.split(os.environ.get("BENCH_ARGS", ""))
        if os.environ.get("BENCH_TRIALS"):
            argv += ["--trials", os.environ["BENCH_TRIALS"]]
    args = p.parse_args(argv)
    if ci:
        args.bundle = Path("vendor-92.zip") if os.getenv("BENCH_SUITE") == "replay-92" else None
        args.profile = os.getenv("BENCH_PRESET") or "release"
        if args.profile not in PROFILES:
            p.error("unknown benchmark profile")
    else:
        args.profile = args.profile or "release"
    args.mode = args.mode or "both"
    try:
        plan = expand(args)
    except ValueError as exc:
        p.error(str(exc))
    if ci:
        suite = os.environ.get("BENCH_SUITE")
        if suite and suite not in ("replay-92", "quick-replay", "umaa-vendors", "both-vendors", "windows-vendors") and not args.official:
            p.error("custom measurements require replay-92, umaa-vendors, both-vendors or windows-vendors")
    return args, plan
