# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Local diagnostic entry point for the paired, self-contained x64 kit."""
import argparse
from datetime import datetime
import hashlib
import os
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools/verification"))
import vendor_bench as bench
import vendor_preflight


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("profile", nargs="?", default="quick", choices=("quick", "standard", "extended"))
    parser.add_argument("mode", nargs="?", default="both", choices=("static", "dynamic", "both"))
    options = parser.parse_args()
    build = ROOT / "runtime"
    for line in (ROOT / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
        expected, name = line.split("  ", 1)
        path = ROOT / name
        if hashlib.sha256(path.read_bytes()).hexdigest() != expected:
            raise ValueError(f"File changed. Extract a fresh copy: {name}")
    args, plan = bench.vendor_plan.parse(["--profile", options.profile, "--mode", options.mode])
    os.environ.update(bench.revisions(build))
    os.environ.pop("GITHUB_STEP_SUMMARY", None)
    os.environ.pop("BENCH_SUITE", None)
    os.environ.pop("BENCH_CPU", None)
    args.output = ROOT / "results" / datetime.now().strftime("%Y%m%d-%H%M%S-%f")
    if os.name != "nt":
        for path in [build / bench.ALLOC, *build.glob("*/benchmarks/vendors/*")]:
            if path.is_file():
                path.chmod(path.stat().st_mode | 0o100)
    programs = bench.verify(build)
    if os.name == "nt":
        # The builder checks transitive PE imports. Resolve the actual libraries
        # again on the destination without requiring Visual Studio.
        import ctypes
        lib = build / "vendor-install/bin"
        with os.add_dll_directory(str(lib)):
            handles = [ctypes.WinDLL(str(lib / name)) for name in
                       ("fastcdr-2.3.dll", "fastdds-3.2.dll", "ddsc.dll")]
    else:
        vendor_preflight.check(programs, build, bench.ALLOC, bench.worker_environment(build))
    print(bench.SYSTEM, options.profile, options.mode, args.trials, "pairs", flush=True)
    bench.run(args, plan, False, build)
    print("Finished:", args.output / ("vendor-" + bench.SYSTEM + ".md"))


if __name__ == "__main__":
    main()
