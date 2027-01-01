# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Validate command wiring with temporary files. Never run fixture binaries."""
from contextlib import redirect_stdout
from io import StringIO
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import vendor_bench as runner
import vendor_plan
import windows_vendor_trials


class LauncherTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve() / "시험 output"
        self.root.mkdir()

    def test_revisions_accept_linux_and_windows(self):
        for suffix in (" (same benchmark harness)", ""):
            log = self.root / "revisions.txt"
            log.write_text(f"XTypes {'1'*40}\nBefore {'2'*40}{suffix}\nCore {'3'*40}\n")
            self.assertEqual(runner.revisions(self.root), {
                "GITHUB_SHA": "1"*40, "BASELINE_SHA": "2"*40, "CORE_SHA": "3"*40})
            log.write_text(log.read_text() + f"Before {'4'*40}\n")
            with self.assertRaises(ValueError):
                runner.revisions(self.root)

    def test_windows_validation(self):
        exe = self.root / "driver.exe"
        exe.write_bytes(b"MZ" + bytes(58) + (64).to_bytes(4, "little") + b"PE\0\0\x64\x86")
        with redirect_stdout(StringIO()):
            windows_vendor_trials.verify_build({exe})
        exe.write_bytes(exe.read_bytes()[:-2] + b"\x4c\x01")
        with self.assertRaises(ValueError):
            windows_vendor_trials.verify_build({exe})

    @unittest.skipUnless(os.name == "posix", "Linux worker layout")
    def test_static_only_needs_six_workers(self):
        for path in {p for _, p in runner.static_order(0, self.root)} | {self.root / runner.ALLOC}:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"\x7fELF\x02\x01" + bytes(12) + b"\x3e\x00")
            path.chmod(0o700)
        idl = self.root / runner.IDL
        idl.parent.mkdir(parents=True)
        idl.write_bytes(b"prepared")
        with patch.object(runner, "COMBINED_IDL_SHA", runner.hashlib.sha256(b"prepared").hexdigest()):
            self.assertEqual(len(runner.verify(self.root, "static")), 6)
            with self.assertRaisesRegex(ValueError, "vendor_access"):
                runner.verify(self.root, "dynamic")
            idl.write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "IDL"):
                runner.verify(self.root, "static")

    def test_worker_plan_paths_and_arguments(self):
        plan = Path.cwd() / "vendor-plan.txt"
        env = dict(XTYPES_BENCH_PLAN=str(plan), BENCH_CPU="0")
        with patch.dict(os.environ, env), patch.object(runner.subprocess, "run") as run:
            build = Path("driver")
            for folder, exe in runner.dynamic_order(3, build):
                runner.run_worker(build, folder, exe, 3, None, env)
                cmd = run.call_args.args[0]
                self.assertEqual(cmd[-3:], [exe, build / runner.IDL, "3"])
                child = run.call_args.kwargs["env"]
                self.assertEqual((folder / child["XTYPES_BENCH_PLAN"]).resolve(), plan)
                self.assertTrue(child["XTYPES_BENCH_PLAN"].isascii())
                self.assertNotIn("LD_PRELOAD", child)
        self.assertEqual(env["XTYPES_BENCH_PLAN"], str(plan))

    def test_ci_session(self):
        with patch.dict(os.environ, BENCH_ARGS="--type Block64 --repeat 3",
                        BENCH_PRESET="quick", BENCH_TRIALS="", BENCH_SUITE="both-vendors"):
            args, _ = vendor_plan.parse([], ci=True)
            self.assertEqual(args.trials, 3)
            origin = Path.cwd()
            with self.assertRaisesRegex(RuntimeError, "worker"):
                with runner.session(args) as build:
                    self.assertEqual(build, runner.ROOT)
                    os.chdir(self.root)
                    os.environ["BENCH_PRESET"] = "interrupted"
                    raise RuntimeError("worker")
            self.assertEqual(Path.cwd(), origin)
            self.assertEqual(os.environ["BENCH_PRESET"], "quick")


if __name__ == "__main__":
    unittest.main()
