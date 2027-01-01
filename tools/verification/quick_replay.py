# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Select a complete, current comparison ZIP without configuring a build toolchain."""
import json
import os
from pathlib import Path
import shutil
import sys
import tarfile
import zipfile

import ci_artifact as ci
import driver_cache
import vendor_bench
from vendor_cache import digest
from vendor_runtime import open_bundle

SYSTEM = vendor_bench.SYSTEM
ARCHIVE = Path("quick-vendor.zip")
ERRORS = ci.ERRORS + (zipfile.BadZipFile, tarfile.TarError)


def validate(root):
    revisions = vendor_bench.revisions(root)
    for k in ("CORE_SHA", "BASELINE_SHA"):
        if revisions[k] != os.environ[k]:
            raise ValueError(k + " mismatch")
    index = json.loads((root / "manifests/drivers.json").read_bytes())
    if index["key"] != driver_cache.cache_key(root):
        raise ValueError("native build inputs, profile, host image or SDK mismatch")
    expected = index["files"][driver_cache.PAYLOAD.as_posix()]
    for path in driver_cache.files(root, SYSTEM == "Windows"):
        if digest(root / path) != expected[path.as_posix()][2]:
            raise ValueError(f"driver digest changed: {path}")
    vendor_bench.verify(root)
    return index.get("compiled_sha", revisions["GITHUB_SHA"])


def select():
    # Unlike partial SDK restore, complete replay requires the portable Core.
    ci.PINNED.update({
        "vendor-build-Linux": (97, 18313112131, "07dc30014eea57b460d5a8d5d8918d139ec066ffd1d45e4e254c19d3e858d6f1"),
        "vendor-build-Windows": (97, 18313212503, "4329431e2472eecdb46cb415ef177d08d63d3eab5395a2685a20bebb4d05260d"),
    })
    os.environ["CMAKE_PREFIX_PATH"] = str(Path(os.environ["RUNNER_TEMP"]) / "vendor-install")
    for number, path in ci.candidates("vendor-build-" + SYSTEM):
        try:
            with open_bundle(path, SYSTEM) as root:
                source = validate(root)
            shutil.copyfile(path, ARCHIVE)
            ci.output("hit", "true")
            ci.note(f"{SYSTEM} {os.environ.get('BENCH_PRESET', 'quick')} · #{number} · verified 8 programs compiled at {source}. No build required.")
            return
        except ERRORS as exc:
            print(f"Cannot replay #{number}: {exc}", flush=True)
    ci.output("hit", "false")
    ci.note(f"{SYSTEM} {os.environ.get('BENCH_PRESET', 'quick')} · no exact build. Proceeding to component-level restore.")


def run():
    args, plan = vendor_bench.vendor_plan.parse([], ci=True)
    if args.profile not in ("quick", "standard", "extended") or args.official:
        raise ValueError("Quick, Standard or Extended only")
    args.bundle = ARCHIVE
    print(vendor_bench.vendor_plan.preview(args, plan).splitlines()[0], flush=True)
    with vendor_bench.session(args) as root:
        vendor_bench.run(args, plan, True, root)



def verified_audit(text, revisions, binaries, checker):
    import re
    lines = revisions.splitlines()
    if not all(any(line.split() == [sha, name] for line in lines)
               for name, sha in binaries.items()):
        return False
    if f"{checker}  benchmarks/vendors/check_block64.py" not in lines:
        return False
    for label in ("Traditional", "Modern"):
        rows = re.findall(r"^- " + label + r" · Block64 XCDR2 · (\d+) calls including warm-up · minimum loads/byte (\d+), stores/byte (\d+)\s*$", text, re.M)
        if len(rows) != 1:
            return False
        calls, reads, writes = map(int, rows[0])
        if calls < 100000 or min(reads, writes) < calls:
            return False
    return True


def audit():
    # Reuse only a full 100k+ per-byte audit of identical optimized executables.
    names = ["build-static/benchmarks/vendors/static_" + v for v in ("TRADITIONAL", "XTYPES")]
    checker = digest(Path("benchmarks/vendors/check_block64.py"))
    # The #96 report predates explicit checker hashes. Pin its reviewed archive
    # AND the checker from that revision. Still require both binary digests.
    if checker == "6107504b7bcf0f92ce195b67e76b2983a19aa96dc93375282098f828b134f54a":
        ci.PINNED["quick-block64-evidence"] = (
            96, 18312803113, "14a82591eac461556bdc5fb67ae653bda7e486795a8b86058482809bd720040f")
    with Path("revisions.txt").open("a", encoding="utf-8") as out:
        print(checker, " benchmarks/vendors/check_block64.py", file=out)
    with open_bundle(ARCHIVE, SYSTEM) as root:
        binaries = {name: digest(root / name) for name in names}
        for number, path in ci.candidates("quick-block64-evidence"):
            try:
                with zipfile.ZipFile(path) as z:
                    report = z.read("block64.md").decode()
                    revisions = z.read("revisions.txt").decode()
                legacy = ci.PINNED.get("quick-block64-evidence")
                if legacy and number == 96 and digest(path) == legacy[2]:
                    revisions += f"\n{checker}  benchmarks/vendors/check_block64.py\n"
                if verified_audit(report, revisions, binaries, checker):
                    Path("block64.md").write_text(report, encoding="utf-8")
                    ci.note(f"Verified Block64 memory audit from #{number} (identical binaries and checker)")
                    return
            except ERRORS as exc:
                print("Invalid trace evidence:", exc)
        Path("audit").mkdir()
        for name in names:
            shutil.copy2(root / name, "audit")
        ci.output("trace", "true")


if __name__ == "__main__":
    {"select": select, "run": run, "audit": audit}[sys.argv[1]]()
