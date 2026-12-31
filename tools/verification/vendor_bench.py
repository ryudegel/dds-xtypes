"""Single entry point for paired benchmarks of prebuilt Windows and Linux drivers."""
from collections import Counter
from contextlib import nullcontext
import csv
from datetime import datetime
import hashlib
import os
from pathlib import Path
import platform
import subprocess
import sys

import vendor_plan
from vendor_subset import check_bodies, summarize
from windows_vendor_trials import measurement_cpu, verify_build

ROOT = Path(__file__).resolve().parents[2]
SYSTEM = "Windows" if os.name == "nt" else "Linux"
CURRENT, BEFORE = Path("."), Path("paired")
EXT = ".exe" if os.name == "nt" else ""
VENDORS = ("XTYPES", "TRADITIONAL", "FAST", "CYCLONE")
IDL = ROOT / "benchmarks/vendors/Telemetry.idl"
ALLOC = ROOT / "build/alloc.so"


def static_order(i):
    # Reverse each mapping's pair on alternate four-round rotations.
    order = (CURRENT, BEFORE) if (i % 2) ^ (i % 8 >= 4) else (BEFORE, CURRENT)
    for j in range(4):
        vendor = VENDORS[(i + j) % 4]
        for folder in order:
            # The external vendors are same-binary controls.
            tree = "before-static" if folder == BEFORE and vendor in VENDORS[:2] else "build-static"
            yield folder, ROOT / tree / "benchmarks/vendors" / f"static_{vendor}{EXT}"


def dynamic_order(i):
    # ABBA order, with 1-based iteration passed to the dynamic mapping rotation.
    order = (BEFORE, CURRENT) if (i - 1) % 4 in (0, 3) else (CURRENT, BEFORE)
    for folder in order:
        tree = "before-dynamic" if folder == BEFORE else "build"
        yield folder, ROOT / tree / f"benchmarks/vendors/vendor_access{EXT}"


def publish(text):
    print(text, end="")
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as stream:
            print(text, file=stream)


def report(script, output, *args, folder=CURRENT, append=False):
    command = [sys.executable, "-B", ROOT / "benchmarks" / script, *args]
    result = subprocess.run(command, cwd=folder, stdout=subprocess.PIPE, check=True,
                            text=True, encoding="utf-8")
    with (folder / output).open("a" if append else "w", encoding="utf-8") as stream:
        stream.write(result.stdout)
    if folder == CURRENT:
        publish(result.stdout)


def finish():
    if os.name == "nt":
        publish("### Windows x64 · UMAA\n\nWindows의 할당 호출 수와 Valgrind Lackey 검사는 "
                "미측정입니다. 해당 진단은 Linux 결과에서 확인합니다.\n")
    for folder in (BEFORE, CURRENT):
        report("vendors/probe_report.py", "tails.md", folder=folder)
    report("vendors/compare_profiles.py", "paired.md")
    report("vendors/regressions.py", "paired.md", append=True)
    report("vendors/vendor_score.py", "paired.md", append=True)
    with open("comparison-score.csv", newline="") as stream:
        counts = Counter(row["mode"] for row in csv.DictReader(stream))
    if counts != {"static": 174, "dynamic": 212, "typed": 16, "bare": 2}:
        raise ValueError(f"unexpected UMAA coverage: {counts}")
    with open("comparison-regressions.csv", newline="") as stream:
        if any(row["repeated"] == "1" for row in csv.DictReader(stream)):
            print("::warning::Repeated XTypes slowdowns require review. See comparison-regressions.csv")


    # Keep the existing 404-case release scorer and precision checks.
    result = subprocess.run([sys.executable, "-B", ROOT / "tools/verification/vendor_platform_report.py",
                             SYSTEM], check=True, stdout=subprocess.PIPE, encoding="utf-8")
    publish(result.stdout)


def verify():
    paths = {exe for _, exe in (*static_order(0), *dynamic_order(1))}
    if os.name == "nt":
        verify_build(paths)
    elif len(paths) != 8 or any(not f.is_file() or not os.access(f, os.X_OK) for f in paths | {ALLOC}):
        raise ValueError("missing executable benchmark drivers or build/alloc.so")
    return sorted(paths)


def metadata(args, plan, cpu, programs):
    model = os.environ.get("BENCH_MODEL") or platform.processor() or platform.machine()
    data = vendor_plan.encode(plan)
    Path("vendor-plan.txt").write_bytes(data.encode("ascii"))
    facts = [f"{key}={os.getenv(key, '')}" for key in (
        "ImageVersion", "RUNNER_ARCH", "VCToolsVersion", "CORE_SHA", "BASELINE_SHA",
        "FASTCDR_SHA", "FASTDDS_SHA", "FASTDDSGEN_SHA", "CYCLONE_SHA", "BENCH_PROFILE")]
    facts.extend([f"{SYSTEM} CPU {model}", f"Measurement CPU {cpu}", f"trials={args.trials}",
                  f"profile={args.profile} mode={args.mode} official={args.official}",
                  f"plan={hashlib.sha256(data.encode()).hexdigest()}"])
    for p in [IDL, *[ROOT / "benchmarks" / path for path in (
            "vendors/static_generated.cpp", "binding_access.cpp", "binding_samples.hpp",
            "vendors/static_cases.py", "vendors/probe.hpp", "vendors/msvc_observe.hpp",
            "vendors/measurement_count.hpp")]]:
        facts.append(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(ROOT).as_posix()}")
    profile = hashlib.sha256("\n".join(facts).encode()).hexdigest()
    os.environ.update(BENCH_CPU=str(cpu), BENCH_PROFILE=profile, BENCH_MODEL=model,
                      XTYPES_TRIALS=str(args.trials), BENCH_UMAA="ON",
                      PYTHONUTF8="1", PYTHONIOENCODING="utf-8")
    os.environ.setdefault("GITHUB_SHA", "candidate")
    os.environ.setdefault("BASELINE_SHA", "baseline")
    with Path("revisions.txt").open("a", encoding="utf-8") as log:
        print(*facts, f"Measurement profile {profile}", sep="\n", file=log)
        for path in programs:
            print(hashlib.sha256(path.read_bytes()).hexdigest(), path.relative_to(ROOT).as_posix(), file=log)


def run_worker(folder, exe, trial, output, env):
    cmd = [exe] if trial is None else [exe, IDL, str(trial)]
    if os.name != "nt":
        cmd = ["taskset", "-c", os.environ["BENCH_CPU"], *cmd]
    subprocess.run(cmd, cwd=folder, stdout=output, check=True, env=env)


def measure(args, plan):
    # Release uses the original eight-column CSV and independent count formula.
    env = os.environ.copy()
    if not args.official:
        env["XTYPES_BENCH_PLAN"] = str(Path("vendor-plan.txt").resolve())
    bodies = {k: row[0] for k, row in plan.items() if k[0] != "TrackData"}
    labels = {k[0] for k in bodies}
    # Even dynamic-only comparisons require verified XCDR bodies. A selected
    # nonempty TrackData history also needs a separate blank root for creation.
    fixture = {(name if name != "TrackData" else "TrackData-0", v): row
               for (name, v), row in plan.items() if args.mode == "dynamic" or name == "TrackData"}
    if fixture:
        path = Path("vendor-fixture.txt").resolve()
        path.write_bytes(vendor_plan.encode(fixture).encode("ascii"))
        setup = dict(env, XTYPES_BENCH_PLAN=str(path), XTYPES_BENCH_FIXTURE="1")
        for folder, exe in static_order(0):
            run_worker(folder, exe, None, subprocess.DEVNULL, setup)
        check_bodies(CURRENT, {k[0] for k in fixture}, {k: v[0] for k, v in fixture.items()})
    for phase in ("static", "dynamic"):
        if args.mode not in ("both", phase):
            continue
        static = phase == "static"
        order = static_order if static else dynamic_order
        for i in range(args.trials):
            print(f"{SYSTEM} {phase} pair {i+1}/{args.trials}", flush=True)
            for folder, exe in order(i if static else i+1):
                name = f"static-{i}.csv" if static else f"access-{i+1}.csv"
                with (folder / name).open("ab" if static else "xb") as output:
                    run_worker(folder, exe, None if static else i+1, output, env)
            if static:
                check_bodies(CURRENT, labels, bodies)
        if args.official:
            for folder in (BEFORE, CURRENT):
                if static:
                    report("vendors/static_report.py", "static.md", folder=folder)
                else:
                    report("access_report.py", "access.md", "vendors", folder=folder)
    if os.name != "nt":
        # Separate glibc allocation pass. Never preload into latency measurements.
        audit = dict(env, LD_PRELOAD=str(ALLOC))
        if args.mode != "dynamic":
            for folder, exe in static_order(0):
                run_worker(folder, exe, None, subprocess.DEVNULL, audit)
        if args.mode != "static":
            for folder, exe in dynamic_order(1):
                run_worker(folder, exe, 1, subprocess.DEVNULL, audit)


def run(args, plan, ci):
    for key in ("XTYPES_TRACE_BLOCK64", "XTYPES_BENCH_PLAN", "XTYPES_BENCH_FIXTURE"):
        if key in os.environ:
            raise ValueError(f"{key} is reserved for the launcher")
    programs = verify()
    if not ci:
        dest = args.output or ROOT / "benchmark-results" / datetime.now().strftime("%Y%m%d-%H%M%S-%f")
        dest.mkdir(parents=True, exist_ok=False)
        os.chdir(dest)
    BEFORE.mkdir(exist_ok=True)
    for folder in (CURRENT, BEFORE):
        for pattern in ("static-*.csv", "access-*.csv", "probes.csv", "allocations.csv", "XTypes-*.bin"):
            if any(folder.glob(pattern)):
                raise ValueError(f"stale measurements in {folder}: {pattern}")
    print("Results", Path.cwd(), flush=True)
    # Existing single-CPU policy, inherited only by the timed children.
    affinity = measurement_cpu() if os.name == "nt" else nullcontext(
        int(os.environ["BENCH_CPU"]) if "BENCH_CPU" in os.environ else min(os.sched_getaffinity(0)))
    with affinity as cpu:
        metadata(args, plan, cpu, programs)
        measure(args, plan)
    if args.official:
        finish()
    else:
        text = summarize(CURRENT, plan, args.mode, args.trials, SYSTEM)
        Path(f"vendor-{SYSTEM}.md").write_text(text, encoding="utf-8")
        publish(text)


def main(argv):
    sys.stdout.reconfigure(encoding="utf-8")
    if argv == ["--verify-build"]:
        verify()
        publish(f"### {SYSTEM} · 정적 6개와 동적 2개의 실행 파일 확인 완료\n\n")
        return
    ci = argv in (["--ci-plan"], ["--ci-run"])
    args, plan = vendor_plan.parse(argv, ci)
    if not ci and args.list_types:
        for name, (v1, v2) in vendor_plan.SIZES.items():
            print(name, v1, v2, "static only" if name == "PositionData" else "")
        return
    desc = f"{args.profile} / {args.mode} / {args.trials} pairs / " + (
        "release" if args.official else "diagnostic")
    print(desc, flush=True)
    if argv == ["--ci-plan"]:
        with Path(os.environ["GITHUB_OUTPUT"]).open("a", encoding="utf-8") as out:
            trace = args.mode != "dynamic" and ("Block64", 2) in plan
            print(f"trials={args.trials}", f"official={str(args.official).lower()}",
                  f"trace={str(trace).lower()}", sep="\n", file=out)
        publish(f"### UMAA · {desc}\n\n")
        return
    if not ci and args.dry_run:
        print("type xcdr bytes set get serialize deserialize create")
        print(vendor_plan.encode(plan), end="")
        return
    run(args, plan, ci)


if __name__ == "__main__":
    main(sys.argv[1:])
