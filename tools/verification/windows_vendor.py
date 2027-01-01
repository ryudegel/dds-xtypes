# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Windows-2022 build of the pinned, paired UMAA comparison; run only in Actions."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import zipfile

ROOT = Path.cwd()
CONTROL = ROOT / "_baseline"
IDL = Path("benchmarks/vendors/Telemetry.idl")
PROFILE = "6b3bc0420eee7ac5365da4d0a7f7322cfede47375039fb3bf0d73ad35790e7b6"
ARCHIVE = Path("tests/umaa/fixtures/6.0-exp/umaa-6.0-idl-with-exp-services.zip")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_profile():
    if digest(IDL) != PROFILE or digest(CONTROL / IDL) != PROFILE:
        raise ValueError("UMAA IDL must match the Linux comparison profile")


def prepare():
    with Path("revisions.txt").open("w", encoding="utf-8") as log:
        for repo, label, var in ((".", "XTypes", "GITHUB_SHA"), ("_core", "Core", "CORE_SHA"),
                                 ("_baseline", "Before", "BASELINE_SHA"), ("_shapes", "Shapes", "SHAPES_SHA")):
            actual = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
            if actual != os.environ[var]:
                raise ValueError("unexpected revision in " + repo)
            print(label, actual, file=log)
    if IDL.read_bytes() != (CONTROL / IDL).read_bytes():
        raise ValueError("control starts from a different Telemetry.idl")
    if digest(ARCHIVE) != "15e71e24df4663e8b4891c461f0e37823bce5087f0b5d5a52667f3c25cb56d08":
        raise ValueError("UMAA fixture mismatch")
    with zipfile.ZipFile(ARCHIVE) as archive:
        for info in archive.infolist():
            if info.filename.startswith("UMAA/") and info.filename.endswith(".idl"):
                archive.extract(info, "_umaa")
    # The existing Shapes reader verifies the original Git blob, including line endings.
    Path("_shapes/ShapeType.idl").write_bytes(subprocess.check_output(
        ["git", "-C", "_shapes", "show", "HEAD:ShapeType.idl"]))
    with Path("revisions.txt").open("ab") as log:
        subprocess.run([sys.executable, "-B", "benchmarks/vendors/umaa_profile.py"], stdout=log, check=True)
    # Both products keep their own engine and IDL generator. The entire
    # measurement harness, including Windows-only filename handling, must match.
    shutil.copytree("benchmarks", CONTROL / "benchmarks", dirs_exist_ok=True,
                    ignore=shutil.ignore_patterns("results", "__pycache__"))
    with Path("revisions.txt").open("ab") as log:
        subprocess.run([sys.executable, "-B", "tools/verification/public_import_baseline.py", CONTROL],
                       stdout=log, check=True)
    verify_profile()
    Path("paired").mkdir()


def build(phase):
    static = phase == "static"
    args = ["-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_CXX_STANDARD=17",
            "-DXTYPES_UMAA_PROFILE=ON", "-DXTYPES_BUILD_TESTS=ON",
            "-DDDS_CDR_PORTABLE_ONLY=ON", "-DXTYPES_DDS_CDR_SOURCE_DIR=" + (ROOT / "_core").as_posix(),
            "-DXTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE=ON", "-DXTYPES_COMPARE_VENDORS=ON",
            "-DCMAKE_PREFIX_PATH=" + Path(os.environ["CMAKE_PREFIX_PATH"]).as_posix(),
            "-DCMAKE_TOOLCHAIN_FILE=" + Path(os.environ["CMAKE_TOOLCHAIN_FILE"]).as_posix(),
            "-DVCPKG_TARGET_TRIPLET=x64-windows"]
    if static:
        args += ["-DXTYPES_STATIC_COMPARE=ON",
                 "-DFASTDDSGEN_JAR=" + Path(os.environ["FASTDDSGEN_JAR"]).as_posix()]
    else:
        args += ["-DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON", "-DXTYPES_ENABLE_PSM2012_PREVIEW=ON"]
    for source in (ROOT, CONTROL):
        verify_profile()
        directory = ("build-static" if static else "build") if source == ROOT else "before-" + phase
        targets = ["static_XTYPES", "static_TRADITIONAL"] if static else ["vendor_access"]
        # Independent external codecs alone are eligible for reuse. Both
        # SMART revisions and their mixed DynamicData drivers are always built.
        if static and source == ROOT and os.getenv("WIN_STATIC_REUSED") != "true":
            targets += ["static_FAST", "static_CYCLONE"]
        subprocess.run(["cmake", "-S", source, "-B", directory, *args], check=True)
        subprocess.run(["cmake", "--build", directory, "--parallel", "2", "--target", *targets], check=True)
    verify_profile()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("phase", choices=("prepare", "static", "dynamic"))
    stage = parser.parse_args().phase
    if sys.platform != "win32" or os.getenv("GITHUB_ACTIONS") != "true":
        raise SystemExit("Requires the Windows GitHub Actions runner")
    if stage == "prepare":
        prepare()
    else:
        build(stage)
