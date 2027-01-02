# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Synthetic release checks. No vendor build, network or timing required."""
from contextlib import redirect_stdout
import csv
from hashlib import sha256
import io
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import vendor_release as release
from vendor_platform_report import classify
from vendor_score import APIS, score


class VendorReleaseTest(unittest.TestCase):
    def setUp(self):
        self.candidate = (Path(__file__).resolve().parents[2] / release.IDL).read_bytes().replace(b"\r\n", b"\n")
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(temp.name)
        env = patch.dict(os.environ, GITHUB_SHA="1" * 40, BASELINE_SHA="2" * 40, CORE_SHA="3" * 40,
                         RUNNER_TEMP=temp.name, RUNNER_OS="Linux", BENCH_UMAA="ON", GITHUB_STEP_SUMMARY="summary.md")
        env.start()
        self.addCleanup(env.stop)

    def test_stage_preserves_original_and_handles_crlf(self):
        control = self.candidate.split(b"\n", 3)[3]
        for root, blob in ((Path("."), self.candidate), (Path("_baseline"), control)):
            target = root / release.IDL
            target.parent.mkdir(parents=True)
            target.write_bytes(blob.replace(b"\n", b"\r\n"))
        git = [os.environ["GITHUB_SHA"], self.candidate, os.environ["BASELINE_SHA"], control]
        with patch("subprocess.check_output", side_effect=git):
            release.prepare()
        self.assertEqual(Path("rc1-Telemetry.idl").read_bytes(), self.candidate)
        self.assertEqual(release.IDL.read_bytes(), control)
        self.assertEqual((Path("_baseline") / release.IDL).read_bytes(), control)

    def test_reject_wrong_revision_changed_blob_and_dirty_input(self):
        release.IDL.parent.mkdir(parents=True)
        head = os.environ["GITHUB_SHA"]
        for rev, blob, work in (("0"*40, self.candidate, self.candidate),
                                (head, self.candidate+b"x", self.candidate+b"x"),
                                (head, self.candidate, self.candidate+b"x")):
            release.IDL.write_bytes(work)
            with patch("subprocess.check_output", side_effect=[rev, blob]), self.assertRaises(ValueError):
                release.prepare()
            self.assertEqual(release.IDL.read_bytes(), work)

    def make_plan(self):
        _, plan = release.vendor_plan.parse(["--profile", "release"])
        data = release.vendor_plan.encode(plan).encode("ascii")
        Path("vendor-plan.txt").write_bytes(data)
        combined = f"{release.PROFILE}  {release.IDL.as_posix()}"
        facts = [combined, "trials=80", *(k+"="+os.environ[k] for k in ("CORE_SHA", "BASELINE_SHA", "GITHUB_SHA")),
                 "trials=80", "profile=release mode=both official=True",
                 f"plan={sha256(data).hexdigest()}", combined]
        Path("revisions.txt").write_text("\n".join(facts), encoding="utf-8")
        return plan

    def test_wrong_trial_count_and_plan_rejected(self):
        self.make_plan()
        path = Path("revisions.txt")
        path.write_text(path.read_text().replace("trials=80", "trials=16"))
        with self.assertRaises(ValueError):
            release.verify_plan()
        self.make_plan()
        Path("vendor-plan.txt").write_text("reduced\n")
        with self.assertRaises(ValueError):
            release.verify_plan()

    def test_similarity_boundaries(self):
        for value, other, outcome in ((30, 20, "similar"), (31, 20, "loss"),
                                      (900, 1000, "similar"), (899, 1000, "win"),
                                      (1100, 1000, "similar"), (1101, 1000, "loss"),
                                      (None, 20, "unavailable"), (20, None, "unavailable")):
            self.assertEqual(classify(value, other)[0], outcome)

    def make_scores(self, eligible):
        calls = release.expected_calls(self.make_plan(), "both")
        cases = sorted({k[:4] for k in calls if k[3] != "register_descriptor"})
        self.assertEqual(len(cases), 380)
        # Exactly one outright win. The other qualifying cases tie at 100 ns.
        qualifying = set(cases[:eligible])
        with open("comparison-times.csv", "w", newline="") as out:
            writer = csv.writer(out)
            writer.writerow("mode name xcdr phase api before_ns after_ns".split())
            for k in sorted(calls):
                ns = 100
                if k[4] in APIS[k[0]][:2]:
                    ns = 50 if k[:4] == cases[0] else (100 if k[:4] in qualifying else 120)
                writer.writerow([*k, ns, ns])
        with open("comparison-times.csv", newline="") as source, \
                open("comparison-score.csv", "w", newline="") as dest, redirect_stdout(io.StringIO()):
            score(source, dest)

    def test_pass_at_283_and_fail_at_282_with_report(self):
        self.make_scores(283)
        with redirect_stdout(io.StringIO()):
            release.score()
        result = Path("vendor-B57-Linux.md").read_text(encoding="utf-8")
        for fragment in ("PASS", "283/404", "1/404", "비교 불가 24"):
            self.assertIn(fragment, result)
        self.make_scores(282)
        os.environ["RUNNER_OS"] = "Windows"
        with self.assertRaises(SystemExit), redirect_stdout(io.StringIO()):
            release.score()
        result = Path("vendor-B57-Windows.md").read_text(encoding="utf-8")
        self.assertIn("FAIL", result)
        self.assertIn("282/404", result)

    def test_duplicate_or_substituted_operation_is_not_full_coverage(self):
        self.make_scores(283)
        rows = release.read_rows("Linux")
        expected = release.verify_plan()
        for changed in (rows[:-1], rows[:-1]+[rows[0]], rows[:-1]+[dict(rows[-1], name="replacement")]):
            with self.assertRaises(ValueError):
                release.evaluate(changed, expected, "Linux")


if __name__ == "__main__":
    unittest.main()
