"""Windows launcher for the 80 paired UMAA trials in xtypes-vendor-job.yml.

Build both suites first. Run verify, static, dynamic and report in order. Time only in
the existing executables. Use the same Python validators and scorers as Linux.
"""
import argparse
from collections import Counter
from contextlib import contextmanager
import csv
import ctypes
import hashlib
import os
from pathlib import Path
import platform
import subprocess
import sys

ROOT = Path.cwd()
BEFORE = ROOT / "paired"
VENDORS = ("XTYPES", "TRADITIONAL", "FAST", "CYCLONE")
TRIALS = int(os.getenv("XTYPES_TRIALS", "80"))
IDL = ROOT / "benchmarks/vendors/Telemetry.idl"


def static_order(i):
    # Reverse each mapping's pair on alternate four-round rotations.
    order = (ROOT, BEFORE) if (i % 2) ^ (i % 8 >= 4) else (BEFORE, ROOT)
    for j in range(4):
        vendor = VENDORS[(i + j) % 4]
        for folder in order:
            # The external vendors are same-binary controls.
            tree = "before-static" if folder == BEFORE and vendor in VENDORS[:2] else "build-static"
            yield folder, ROOT / tree / "benchmarks/vendors" / f"static_{vendor}.exe"


def dynamic_order(i):
    # ABBA order, with 1-based iteration passed to the dynamic mapping rotation.
    order = (BEFORE, ROOT) if (i - 1) % 4 in (0, 3) else (ROOT, BEFORE)
    for folder in order:
        tree = "before-dynamic" if folder == BEFORE else "build"
        yield folder, ROOT / tree / "benchmarks/vendors/vendor_access.exe"


@contextmanager
def measurement_cpu():
    # Match taskset's first permitted CPU. Only this launcher and its spawned
    # measurements inherit the mask. Do not change the runner or build process.
    api = ctypes.WinDLL("kernel32", use_last_error=True)
    handle, mask = ctypes.c_void_p, ctypes.c_size_t
    api.GetCurrentProcess.restype = handle
    api.GetProcessAffinityMask.argtypes = (handle, ctypes.POINTER(mask), ctypes.POINTER(mask))
    api.SetProcessAffinityMask.argtypes = (handle, mask)
    process = api.GetCurrentProcess()
    old, system = mask(), mask()
    if not api.GetProcessAffinityMask(process, ctypes.byref(old), ctypes.byref(system)):
        raise ctypes.WinError(ctypes.get_last_error())
    cpu = old.value & -old.value
    if not api.SetProcessAffinityMask(process, cpu):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        yield cpu.bit_length() - 1
    finally:
        if not api.SetProcessAffinityMask(process, old):
            raise ctypes.WinError(ctypes.get_last_error())


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest() + "  " + path.relative_to(ROOT).as_posix()


def metadata(phase):
    # Keep Windows measurements separate from Linux, including build inputs.
    model = os.getenv("BENCH_MODEL") or platform.processor()
    facts = [f"{key}={os.getenv(key, '')}" for key in (
        "ImageVersion", "RUNNER_ARCH", "VCToolsVersion", "CORE_SHA",
        "FASTCDR_SHA", "FASTDDS_SHA", "FASTDDSGEN_SHA", "CYCLONE_SHA")]
    facts += [f"Windows CPU {model}", f"trials={TRIALS}", digest(IDL)]
    facts += [digest(ROOT / "benchmarks" / path) for path in (
        "vendors/static_generated.cpp", "binding_access.cpp", "binding_samples.hpp",
        "vendors/static_cases.py", "vendors/probe.hpp", "vendors/msvc_observe.hpp",
        "vendors/measurement_count.hpp")]
    profile = hashlib.sha256("\n".join(facts).encode()).hexdigest()
    os.environ.update(BENCH_MODEL=model, BENCH_PROFILE=profile)
    revisions = ROOT / "revisions.txt"
    if phase == "static":
        with revisions.open("a", encoding="utf-8") as stream:
            print(*facts, f"Measurement profile {profile}", sep="\n", file=stream)
    elif f"Measurement profile {profile}" not in revisions.read_text(encoding="utf-8").splitlines():
        raise ValueError("measurement profile changed after static trials")


def check_bodies():
    # Only the Windows filename escapes ':' as '_'. CSVs keep the IDL spelling.
    files = list(ROOT.glob("XTypes-*.bin"))
    if len(files) != 29 * 2:
        raise ValueError(f"incomplete XTypes static output: {len(files)} files")
    for path in files:
        reference = path.read_bytes()
        if not reference:
            raise ValueError(f"empty sample: {path}")
        suffix = path.name[len("XTypes-"):]
        for folder in (ROOT, BEFORE):
            for vendor in ("XTypes", "Traditional", "FastDDS", "Cyclone"):
                if vendor == "Cyclone" and suffix.startswith("UMAA__") and suffix.endswith("-1.bin"):
                    continue  # Same Cyclone nested APPENDABLE exclusion as Linux.
                other = folder / f"{vendor}-{suffix}"
                if other != path and other.read_bytes() != reference:
                    raise ValueError(f"wire bytes differ: {path} vs {other}")


def verify_build():
    # Check the exact paths that the two launchers will use. The two external
    # static vendors intentionally share their executables between both sides.
    paths = {exe for order in (static_order(0), dynamic_order(1)) for _, exe in order}
    if len(paths) != 8:
        raise ValueError("expected six static and two dynamic Windows executables")
    for path in sorted(paths):
        with path.open("rb") as stream:
            if stream.read(2) != b"MZ":
                raise ValueError(f"invalid Windows executable: {path}")
            stream.seek(60)
            stream.seek(int.from_bytes(stream.read(4), "little"))
            # PE signature followed by IMAGE_FILE_MACHINE_AMD64 (0x8664).
            if stream.read(6) != b"PE\0\0\x64\x86":
                raise ValueError(f"expected x64 Windows executable: {path}")
        print(path.relative_to(ROOT))
    publish("### Windows x64 · 빌드 확인\n\n후보와 기준본의 정적 6개, 동적 2개 실행 파일을 확인했습니다.\n")


def measure(phase):
    static = phase == "static"
    order = static_order if static else dynamic_order
    start = 0 if static else 1
    prefix = "static" if static else "access"
    BEFORE.mkdir(exist_ok=True)
    for folder in (ROOT, BEFORE):
        if list(folder.glob(prefix + "-[0-9]*.csv")) or (static and (folder / "probes.csv").exists()):
            raise ValueError(f"stale {phase} measurements in {folder}")
    with measurement_cpu() as cpu, (ROOT / "revisions.txt").open("a", encoding="utf-8") as revisions:
        print(f"Measurement CPU {cpu} ({phase})", file=revisions)
        for exe in sorted({exe for _, exe in order(start)}):
            print(digest(exe), file=revisions)
        for i in range(start, start + TRIALS):
            print(f"Windows {phase} pair {i-start+1}/{TRIALS}", flush=True)
            for folder, exe in order(i):
                args = [exe] if static else [exe, IDL, str(i)]
                with (folder / f"{prefix}-{i}.csv").open("ab" if static else "xb") as output:
                    subprocess.run(args, cwd=folder, stdout=output, check=True)
            if static:
                check_bodies()


def publish(text):
    print(text, end="")
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as stream:
            print(text, file=stream)


def report(script, output, *args, folder=ROOT, append=False):
    command = [sys.executable, "-B", ROOT / "benchmarks" / script, *args]
    result = subprocess.run(command, cwd=folder, stdout=subprocess.PIPE, check=True,
                            text=True, encoding="utf-8")
    with (folder / output).open("a" if append else "w", encoding="utf-8") as stream:
        stream.write(result.stdout)
    if folder == ROOT:
        publish(result.stdout)


def recorded_cpu(revisions):
    # Each phase runs in its own process. Report the CPU used by both.
    entries = [line.split() for line in revisions.splitlines() if line.startswith("Measurement CPU ")]
    if (len(entries) != 2 or any(len(e) != 4 or not e[2].isdecimal() for e in entries)
            or {e[3] for e in entries} != {"(static)", "(dynamic)"} or entries[0][2] != entries[1][2]):
        raise ValueError("missing or inconsistent Windows measurement CPU records")
    return entries[0][2]


def finish():
    os.environ["BENCH_CPU"] = recorded_cpu((ROOT / "revisions.txt").read_text(encoding="utf-8"))
    publish("### Windows x64 · UMAA\n\nWindows의 할당 호출 수와 Valgrind Lackey 검사는 "
            "미측정입니다. 해당 진단은 Linux 결과에서 확인합니다.\n")
    for folder in (BEFORE, ROOT):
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


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("phase", choices=("verify", "static", "dynamic", "report"))
    phase = parser.parse_args().phase
    if sys.platform != "win32":
        raise SystemExit("Windows runner required")
    if TRIALS != 80:
        raise ValueError("Windows UMAA comparison requires 80 complete pairs")
    sys.stdout.reconfigure(encoding="utf-8")
    os.environ.update(PYTHONUTF8="1", PYTHONIOENCODING="utf-8",
                      XTYPES_TRIALS=str(TRIALS), BENCH_UMAA="ON")
    if phase == "verify":
        verify_build()
        return
    metadata(phase)
    if phase == "report":
        finish()
    else:
        measure(phase)
        for folder in (BEFORE, ROOT):
            if phase == "static":
                report("vendors/static_report.py", "static.md", folder=folder)
            else:
                report("access_report.py", "access.md", "vendors", folder=folder)


if __name__ == "__main__":
    main()
