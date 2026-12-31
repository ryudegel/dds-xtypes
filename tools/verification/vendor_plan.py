"""Expand one public benchmark command into a common, checked per-wire-size plan."""
import argparse
import os
from pathlib import Path
import re
import shlex
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "benchmarks/vendors"))
from static_cases import EXTRA, WIDTHS, expected_body

PROFILES = {"quick": 8, "standard": 16, "extended": 40, "release": 80}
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


def select(types, mode):
    labels = set()
    if types == ["all"]:
        labels.update(SIZES)
        if mode == "dynamic":
            labels.remove("PositionData")
        return labels
    for value in types:
        for item in value.split(","):
            label = re.sub(r"^TrackData([0-9]+)$", r"TrackData-\1", item.strip())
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


def row(size, args, rules):
    fallback = args.calls or min(100000, max(101, 64000000 // size))
    by_size = {op: n for low, high, op, n in rules if low <= size <= high}
    # A phase-specific size rule always overrides the whole-band setting.
    return (size, *(by_size.get(op, by_size.get(None, getattr(args, op) or fallback))
                    for op in OPERATIONS))


def expand(args):
    args.trials = args.trials or PROFILES[args.profile]
    labels = select(args.types or ["all"], args.mode)
    if args.mode == "static" and (args.create or args.get):
        raise ValueError("--create and --get require a dynamic driver")
    rules = rules_for(args.size)
    if args.mode == "static" and any(op in ("create", "get") for _, _, op, _ in rules):
        raise ValueError("create/get size rules require a dynamic driver")
    plan = {(name, v): row(size, args, rules) for name in sorted(labels)
            for v, size in enumerate(SIZES[name], 1)}
    # DynamicData creation precedes filling history. A TrackData subset still
    # needs the root's empty-history reference without timing the extra variant.
    if args.mode != "static" and "TrackData-0" not in labels and any(
            name.startswith("TrackData-") for name in labels):
        for v in (1, 2):
            plan["TrackData", v] = row(84, args, rules)
    if args.get and not labels.intersection(WIDTHS):
        raise ValueError("--get requires a generated field sample (e.g. Record128)")
    if args.create and labels == {"PositionData"}:
        raise ValueError("PositionData has no DynamicData creation benchmark")
    for low, high, op, _ in rules:
        def applicable(name):
            if op == "get":
                return name in WIDTHS
            if op == "create":
                return name != "PositionData" and (not name.startswith("TrackData-") or name == "TrackData-0")
            return name != "TrackData" or op is None
        if not any(applicable(k[0]) and low <= v[0] <= high for k, v in plan.items()):
            raise ValueError(f"size rule does not match selected operations: {low}-{high} {op or 'all'}")
    args.official = (args.profile == "release" and args.trials == 80 and
                     args.mode == "both" and labels == SIZES.keys() and not rules
                     and not args.calls and not any(getattr(args, op) for op in OPERATIONS))
    return plan


def encode(plan):
    return "".join(" ".join(map(str, (*k, *v))) + "\n" for k, v in sorted(plan.items()))


class Once(argparse.Action):
    def __call__(self, parser, namespace, values, option_string=None):
        if getattr(namespace, self.dest) is not None:
            parser.error(f"duplicate option: {option_string}")
        setattr(namespace, self.dest, values)


def parse(argv, ci=False):
    p = argparse.ArgumentParser(allow_abbrev=False, add_help=not ci,
        description="Run the already built paired UMAA benchmarks. Only the unchanged release plan is official.")
    if not ci:
        p.add_argument("--profile", choices=PROFILES, type=str.lower, action=Once)
        p.add_argument("--list-types", action="store_true")
        p.add_argument("--dry-run", action="store_true", help="show workload without running executables")
        p.add_argument("--output", type=Path, action=Once, help="new directory for raw files and reports")
    p.add_argument("--mode", choices=("static", "dynamic", "both"), action=Once)
    p.add_argument("--type", "--types", dest="types", action="append", help="comma list or repeat the option")
    p.add_argument("--trials", type=lambda s: number(s, 1000), action=Once, help="paired repetitions (1..1000)")
    p.add_argument("--calls", type=number, action=Once, help="default calls per timed operation")
    for op in OPERATIONS:
        names = ["--" + op] + (["--input"] if op == "set" else [])
        p.add_argument(*names, dest=op, type=number, action=Once, help="measured calls per trial")
    p.add_argument("--size", action="append", default=[], metavar="LOW[-HIGH][:OP]=COUNT",
                   help="inclusive body byte range; repeat for separate sizes and operations")
    if ci:
        argv = shlex.split(os.environ.get("BENCH_ARGS", ""))
        if os.environ.get("BENCH_TRIALS"):
            argv += ["--trials", os.environ["BENCH_TRIALS"]]
    args = p.parse_args(argv)
    if ci:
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
        if suite and suite not in ("umaa-vendors", "both-vendors", "windows-vendors") and not args.official:
            p.error("custom measurements require umaa-vendors, both-vendors or windows-vendors")
    return args, plan
