# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Build an offline kit from the two immutable #97 vendor archives."""
from pathlib import Path
import os
import shutil
import sys
import zipfile
import vendor_bench as bench
import vendor_preflight
from vendor_runtime import open_bundle
from vendor_cache import digest

WINDOWS = os.name == "nt"
KIT = Path("DDS-" + bench.SYSTEM).resolve()
BUILD = KIT / "runtime"
PYTHON = KIT / "python"
ROOT = Path(__file__).resolve().parents[2]
ARCHIVE = Path("source.zip")
EXPECTED = ("4329431e2472eecdb46cb415ef177d08d63d3eab5395a2685a20bebb4d05260d" if WINDOWS
            else "07dc30014eea57b460d5a8d5d8918d139ec066ffd1d45e4e254c19d3e858d6f1")


def copy(src, dest):
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(src, dest)


def runtime():
    if WINDOWS:
        # Official embeddable Python package, signed interpreter verified by CI.
        shutil.copytree("embedded", PYTHON)
    else:
        ver = f"python{sys.version_info.major}.{sys.version_info.minor}"
        lib = Path(sys.base_prefix) / "lib" / ver
        copy(Path(sys.executable).resolve(), PYTHON / "bin/python3")
        shutil.copytree(lib, PYTHON / "lib" / ver, ignore=shutil.ignore_patterns(
            "__pycache__", "*.pyc", "site-packages", "dist-packages", "test", "tests",
            "config-*", "ensurepip", "tkinter", "idlelib", "turtledemo"))
        copy(Path("/usr/share/doc") / ver / "copyright", PYTHON / "copyright")


def prepare(root):
    for path in [*bench.verify(root), root / bench.IDL, root / "revisions.txt"]:
        copy(path, BUILD / path.relative_to(root))
    original = bench.IDL.parent / "original"
    if (root / original).is_dir():
        shutil.copytree(root / original, BUILD / original)
    shutil.copytree(root / "licenses", BUILD / "licenses")
    if WINDOWS:
        for folder in ("vendor-install/bin", "vcpkg/bin"):
            for dll in (root / folder).glob("*.dll"):
                if not dll.name.startswith("cycloneddsidl"):
                    copy(dll, BUILD / "vendor-install/bin" / dll.name)
    else:
        copy(root / bench.ALLOC, BUILD / bench.ALLOC)
        dest = BUILD / "vendor-install/lib"
        for name in ("libddsc.so.11", "libfastcdr.so.2", "libfastdds.so.3.2",
                     "libdds_security_crypto.so", "libdds_security_ac.so", "libdds_security_auth.so"):
            copy(root / "vendor-install/lib" / name, dest / name)
        for name in ("libfoonathan_memory.so.0.7.3", "libtinyxml2.so.10"):
            copy(Path("runtime-libs/usr/lib/x86_64-linux-gnu") / name, dest / name)
        for path in Path("runtime-libs/usr/share/doc").glob("*/copyright"):
            copy(path, BUILD / "licenses" / path.parent.name / "copyright")
    (BUILD / "SHA256SUMS").write_bytes("".join(
        f"{digest(p)}  {p.relative_to(BUILD).as_posix()}\n"
        for p in sorted(BUILD.rglob("*")) if p.is_file()).encode("utf-8"))
    vendor_preflight.check(bench.verify(BUILD), BUILD, bench.ALLOC, bench.worker_environment(BUILD))


def main():
    if digest(ARCHIVE) != EXPECTED:
        raise ValueError("Wrong #97 artifact")
    KIT.mkdir()
    with open_bundle(ARCHIVE, bench.SYSTEM) as root:
        prepare(root)
    runtime()
    for name in ("vendor_bench", "vendor_plan", "vendor_preflight", "vendor_subset",
                 "vendor_platform_report", "windows_vendor", "windows_vendor_trials"):
        rel = Path("tools/verification") / (name + ".py")
        copy(ROOT / rel, KIT / rel)
    for name in ("static_cases.py", "vendor_score.py"):
        rel = Path("benchmarks/vendors") / name
        copy(ROOT / rel, KIT / rel)
    copy(ROOT / "tools/verification/desktop.py", KIT / "compare.py")
    if WINDOWS:
        (KIT / "Run.cmd").write_bytes(r"""@echo off
setlocal
chcp 65001 >nul
pushd "%~dp0" || exit /b 1
"python\python.exe" -I -B -X utf8 -u compare.py %*
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" echo Benchmark failed. Check the messages above.
if not defined CI pause
exit /b %rc%
""".replace("\n", "\r\n").encode("ascii"))
    else:
        script = KIT / "Run.sh"
        script.write_text('''#!/bin/sh
set -eu
cd "$(dirname "$0")"
test -x python/bin/python3 || chmod u+x python/bin/python3
exec ./python/bin/python3 -I -S -B -X utf8 -u compare.py "$@"
''')
        script.chmod(0o755)
    files = sorted(p for p in KIT.rglob("*") if p.is_file())
    sums = KIT / "SHA256SUMS"
    sums.write_bytes("".join(f"{digest(p)}  {p.relative_to(KIT).as_posix()}\n"
                             for p in files).encode("utf-8"))
    with zipfile.ZipFile("kit.zip", "w", zipfile.ZIP_DEFLATED) as z:
        for p in [*files, sums]:
            z.write(p, p.relative_to(KIT.parent))


if __name__ == "__main__":
    main()
