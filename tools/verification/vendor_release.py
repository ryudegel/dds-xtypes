# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Stage the reviewed B53 fixture and evaluate one B57 runner's raw results."""
import argparse
from collections import Counter
from hashlib import sha256
import os
from pathlib import Path
import subprocess

import vendor_plan
from vendor_platform_report import key, read_rows
from vendor_subset import expected_calls
from windows_vendor import IDL, PROFILE


CANDIDATE = "639f7a087d7d88787f85ae6216020ba9c7dca53804f2d41e73c02a0c6782a7ef"
CONTROL = "3d4cb2b0e5abe3556b03cacf3fcb10ea528ab961dd33a4a5711540fe1c0bd40e"


def checked_blob(root, revision, digest):
    if subprocess.check_output(["git", "-C", root, "rev-parse", "HEAD"], text=True).strip() != revision:
        raise ValueError(f"unexpected benchmark revision in {root}")
    blob = subprocess.check_output(["git", "-C", root, "show", "HEAD:" + IDL.as_posix()])
    path = root / IDL
    # Git for Windows may convert LF to CRLF. Check both the Git object and the checkout.
    if (sha256(blob).hexdigest() != digest or path.is_symlink() or
            path.read_bytes() not in (blob, blob.replace(b"\n", b"\r\n"))):
        raise ValueError(f"unexpected benchmark input in {root}")
    return blob


def prepare():
    baseline = Path("_baseline")
    candidate = checked_blob(Path("."), os.environ["GITHUB_SHA"], CANDIDATE)
    control = checked_blob(baseline, os.environ["BASELINE_SHA"], CONTROL)
    if candidate.split(b"\n", 3)[-1] != control:
        raise ValueError("model differs beyond the approved three-line notice")
    # Preserve the original. Only the disposable runner checkouts receive the B53 input.
    (Path(os.environ["RUNNER_TEMP"]) / "rc1-Telemetry.idl").write_bytes(candidate)
    for dest in (IDL, baseline / IDL):
        dest.write_bytes(control)
    Path("vendor-inputs.txt").write_text(
        f"{CANDIDATE}  candidate Git blob\n{CONTROL}  control Git blob and staged input\n"
        f"{PROFILE}  expected combined UMAA IDL\n", encoding="utf-8")


def verify_plan():
    args, plan = vendor_plan.parse(["--profile", "release"])
    data = Path("vendor-plan.txt").read_bytes()
    if not (args.official and args.trials == 80 and args.mode == "both"
            and data == vendor_plan.encode(plan).encode("ascii")):
        raise ValueError("B57 requires the full Release plan")
    facts = Path("revisions.txt").read_text(encoding="utf-8-sig").splitlines()
    # Linux also logs the IDL and trial count during compilation. Check the launcher's
    # own block, starting with its first repository SHA, after all build records.
    facts = facts[facts.index("CORE_SHA=" + os.environ["CORE_SHA"]):]
    for entry in ("trials=80", "profile=release mode=both official=True",
                  f"plan={sha256(data).hexdigest()}",
                  f"{PROFILE}  {IDL.as_posix()}",
                  *(f"{k}={os.environ[k]}" for k in ("GITHUB_SHA", "CORE_SHA", "BASELINE_SHA"))):
        if facts.count(entry) != 1:
            raise ValueError(f"missing or ambiguous B57 evidence for {entry}")
    return {(mode, name, str(v), phase)
            for mode, name, v, phase, _ in expected_calls(plan, args.mode)}


def evaluate(rows, expected, system):
    if len(rows) != 404 or len(expected) != 404 or {key(row) for row in rows} != expected:
        raise ValueError("B57 requires all 404 unique Release operations")
    counts = Counter(row["best_class"] for row in rows)
    strict = sum(int(row["after_win"]) for row in rows)
    # Keep every unavailable case in the denominator. Compare before rounding.
    eligible = counts["win"] + counts["similar"]
    passed = eligible * 100 >= 70 * len(rows)
    report = (f"## B57 · {system} · {'PASS' if passed else 'FAIL'}\n\n"
              f"우세 + 유사 **{eligible}/404 ({eligible / len(rows):.2%})** · 합격선 283/404 (70% 이상)\n\n"
              f"우세 {counts['win']} · 유사 {counts['similar']} · 열세 {counts['loss']} · "
              f"비교 불가 {counts['unavailable']}\n\n"
              "DDS XTypes와 외부 구현에서 각각 가장 빠른 시간을 비교했습니다. "
              "절대 차이 10ns 이내 또는 외부 대비 10% 이내인 경우 유사로 집계했습니다. "
              f"기존 엄격 승리 점수는 {strict}/404입니다.\n")
    return passed, report


def score():
    system = os.environ["RUNNER_OS"]
    passed, report = evaluate(read_rows(system), verify_plan(), system)
    Path(f"vendor-B57-{system}.md").write_text(report, encoding="utf-8")
    with Path(os.environ["GITHUB_STEP_SUMMARY"]).open("a", encoding="utf-8") as summary:
        summary.write(report)
    print(report)
    if not passed:
        raise SystemExit(f"B57 {system} below 70%")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("prepare", "score"))
    if parser.parse_args().action == "prepare":
        prepare()
    else:
        score()
