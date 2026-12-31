"""Local B32 measurements. Pass an executable directory, a new results directory and a CPU number."""
import csv
import io
import itertools
import math
from pathlib import Path
import random
import statistics
import subprocess
import sys

bin_dir, dest = map(Path, sys.argv[1:3])
cpu = sys.argv[3]
dest.mkdir(parents=True, exist_ok=False)


def run(name, *args):
    return subprocess.check_output(["taskset", "-c", cpu, bin_dir / name, *args], text=True)


def write(filename, rows):
    with (dest / filename).open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerows(rows)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def application(matrix):
    title = "matrix" if matrix else "latency"
    rows = {}
    trials = []
    for trial in range(5):
        raw = run("app", "--matrix") if matrix else run("app")
        reader = csv.reader(io.StringIO(raw))
        fields = next(reader)
        seen = set()
        for row in reader:
            key = tuple(row[:3])
            require(len(row) == 10 and key not in seen, row)
            seen.add(key)
            require(all(math.isfinite(float(v)) and float(v) > 0 for v in row[3:]), row)
            require(float(row[6]) <= float(row[7]) <= float(row[8]), row)
            require(abs(float(row[9]) * float(row[5]) / 1e9 - 1) < 0.0001, row)
            require(int(row[4]) % 101 == 0, row)
            rows.setdefault(key, []).append(row)
            trials.append([trial + 1, *row])
        require(len(seen) == (192 if matrix else 20) and seen == rows.keys(), "unexpected inventory")
        require({k[0] for k in seen} == {"XCDR1", "XCDR2"}, "unexpected versions")
        require({k[1:] for k in seen if k[0] == "XCDR1"} ==
                {k[1:] for k in seen if k[0] == "XCDR2"}, "asymmetric inventory")
    summary = []
    for group in rows.values():
        require(len(group) == 5 and all(r[:5] == group[0][:5] for r in group), "workload drift")
        summary.append([*group[0][:5], *(statistics.median(float(r[i]) for r in group) for i in range(5, 10))])
    write("application-" + title + ".csv", [fields, *summary])
    write(title + "-runs.csv", [["trial", *fields], *trials])
    print(title, len(summary), flush=True)


def stress():
    data = run("octet_latency")
    rows = list(csv.DictReader(io.StringIO(data)))
    expected = set(itertools.product((65536, 1048576, 10485760), ("XCDR1", "XCDR2"), ("LE", "BE"), (39, 60)))
    for r in rows:
        expected.remove((int(r["bytes"]), r["version"], r["order"], int(r["table"])))
        require(r["runs"] == "128" and int(r["peak"]) >= int(r["charged"]), r)
        for phase in ("tx", "rx"):
            a, b, c = (float(r[f"{phase}_p{k}_ns"]) for k in (50, 95, 99))
            require(0 < a <= b <= c and float(r[phase + "_MiB_s"]) > 0, r)
    require(not expected, "missing stress combination")
    (dest / "octet-latency.csv").write_text(data)
    print("octet", len(rows), flush=True)


def compare():
    rng = random.Random(945)
    names = ("primitive", "flat", "graph", "bare_policy", "convert")
    trials = [["link", "pair", "phase", "baseline_ns", "current_ns"]]
    report = [["link", "phase", "baseline_ns", "current_ns", "paired_pct", "low95", "high95"]]
    for suffix in ("", "-sorted"):
        label = "name" if suffix else "default"
        values = {name: [] for name in names}
        order = [("baseline", "current"), ("current", "baseline")] * 50
        rng.shuffle(order)
        for i, pair in enumerate(order):
            timing = {}
            for version in pair:
                pairs = [line.split() for line in run(version + suffix).splitlines()]
                require(tuple(k for k, _ in pairs) == names, pairs)
                timing[version] = {k: float(v) for k, v in pairs}
            for name in names:
                a, b = (timing[v][name] for v in ("baseline", "current"))
                require(a > 0 and b > 0, name)
                trials.append([label, i + 1, name, a, b])
                values[name].append((a, b, (b/a - 1)*100))
        for name, data in values.items():
            change = [x[2] for x in data]
            boot = sorted(statistics.median(rng.choices(change, k=len(change))) for _ in range(3000))
            stats = [*map(statistics.median, zip(*data)), boot[75], boot[2924]]
            report.append([label, name, *(round(x, 3) for x in stats)])
        print(label, report[-1], flush=True)
    write("comparison.csv", report)
    write("pairs.csv", trials)


application(False)
application(True)
stress()
compare()
