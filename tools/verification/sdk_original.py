# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise the relocated binary SDK against the original UMAA IDL and RTI XML."""
from collections import Counter
import csv
import math
from pathlib import Path
import subprocess
import sys

RTI_SHA = "ecb923646e7f3fe569b773c3946444e793d8a8be"
APIS = ("traditional-uri", "traditional-document", "modern-uri")


def verify_public(out):
    # 토픽 수만 같아도 한 경로가 중복되고 다른 경로가 빠질 수 있다.
    expected = Counter()
    for fmt in ("idl", "xml"):
        lines = (out / (fmt + ".txt")).read_text(encoding="utf-8").splitlines()
        names = [name for line in lines for name in line.split("\t")[1:]]
        if len(names) != 397 or len(set(names)) != 397:
            raise ValueError(f"unexpected {fmt} topic inventory")
        expected.update((fmt, name, api) for name in names for api in APIS)
    with (out / "public.csv").open(encoding="utf-8", newline="") as stream:
        actual = Counter()
        for row in csv.DictReader(stream):
            if row["status"] != "PASS":
                raise ValueError(f"SDK public import failed: {row}")
            actual[row["format"], row["name"], row["api"]] += 1
    if actual != expected:
        raise ValueError("incomplete, duplicate or unexpected SDK public import")
    print("SDK original IDL/XML public API checks passed:", len(actual))


def verify_index(out):
    expected = Counter(tuple(line.split()) for line in
                       (out / "manifest.txt").read_text(encoding="utf-8").splitlines())
    if len(expected) != 858 or any(count != 1 for count in expected.values()):
        raise ValueError("unexpected original IDL declaration inventory")
    with (out / "index.csv").open(encoding="utf-8", newline="") as stream:
        actual = Counter()
        for row in csv.DictReader(stream):
            if row["path_ok"] != "1" or row["build_ok"] != "1" or row["expected"] != row["actual"]:
                raise ValueError(f"SDK declaration mismatch: {row}")
            actual[row["type"], row["kind"], row["expected"]] += 1
    if actual != expected:
        raise ValueError("incomplete, duplicate or unexpected SDK declaration")
    times = (out / "index-ms.csv").read_text(encoding="utf-8").splitlines()
    if len(times) != 31 or not all(math.isfinite(float(v)) and float(v) > 0 for v in times):
        raise ValueError("incomplete or invalid index timings")
    print("SDK original IDL declarations checked:", len(actual))


def main():
    sha = subprocess.check_output(["git", "-C", "_rti", "rev-parse", "HEAD"], text=True).strip()
    if sha != RTI_SHA:
        raise ValueError("unexpected original RTI XML revision")
    with Path("revisions.txt").open("a", encoding="utf-8") as stream:
        print("RTI XML", sha, file=stream)
    out, build = Path("_a09"), Path("installed-original")
    subprocess.run([sys.executable, "-B", "tests/umaa/perf.py", "prepare-inputs"], check=True)
    with (out / "manifest.txt").open("wb") as stream:
        subprocess.run([sys.executable, "-B", "tests/umaa/idl_index_manifest.py", "_umaa"],
                       stdout=stream, check=True)

    sdk = Path("relocated sdk").resolve(strict=True)
    subprocess.run(["cmake", "-S", "tests/installed_original", "-B", build,
                    "-DCMAKE_BUILD_TYPE=Release", "-DCMAKE_CXX_STANDARD=17",
                    "-DSDK=" + sdk.as_posix()], check=True)
    subprocess.run(["cmake", "--build", build, "--config", "Release", "--parallel", "2"], check=True)
    exe = build / "bin"
    suffix = ".exe" if sys.platform == "win32" else ""
    # 공개 경로 오류가 있더라도 인덱스 진단 자료를 함께 남긴다.
    public = subprocess.run([exe / ("public_import" + suffix)])
    with (out / "index-ms.csv").open("wb") as stream:
        subprocess.run([exe / ("original_build" + suffix), "_umaa"], stdout=stream, check=True)
    with (out / "manifest.txt").open("rb") as source, (out / "index.csv").open("wb") as stream:
        subprocess.run([exe / ("original_index" + suffix), "_umaa"],
                       stdin=source, stdout=stream, check=True)
    verify_index(out)
    public.check_returncode()
    verify_public(out)


if __name__ == "__main__":
    main()
