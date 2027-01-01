# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise command expansion and scheduling without running vendor builds."""
from collections import Counter
from contextlib import redirect_stderr
import io
import os
from pathlib import Path
import shlex
import unittest
from unittest.mock import patch

from vendor_bench import BEFORE, CURRENT, dynamic_order, static_order
from vendor_plan import parse, encode, preview
from vendor_subset import expected_calls


class PlanTest(unittest.TestCase):
    def test_pinned_replay_uses_same_quick_plan(self):
        with patch.dict(os.environ, {"BENCH_SUITE": "replay-92", "BENCH_PRESET": "quick"}, clear=True):
            args, plan = parse([], ci=True)
            self.assertEqual(args.bundle, Path("vendor-92.zip"))
            self.assertEqual((args.mode, args.trials, args.official), ("both", 8, False))
            self.assertEqual(plan, parse(["--profile", "quick"])[1])
            os.environ["BENCH_SUITE"] = "both-vendors"
            self.assertIsNone(parse([], ci=True)[0].bundle)

    def test_presets_and_default_contract(self):
        for preset, n in (("quick", 8), ("standard", 16), ("extended", 40), ("release", 80)):
            args, plan = parse(["--profile", preset])
            self.assertEqual((args.trials, args.official, len(plan)), (n, n == 80, 58))
            for size, *calls in plan.values():
                cap = {"standard": 10000, "extended": 30000}.get(preset, 100000)
                n_calls = (min(256, max(8, 65536 // size)) if preset == "quick"
                           else min(cap, max(101, 64000000 // size)))
                fields = min(4096, max(8, 131072 // size)) if preset == "quick" else n_calls
                self.assertEqual(calls, [fields, fields, n_calls, n_calls, n_calls])
            keys = {key[:4] for key in expected_calls(plan, "both")}
            self.assertEqual(Counter(k[0] for k in keys), dict(static=174, dynamic=212, typed=16, bare=2))
        self.assertTrue(parse([])[0].official)
        for args in ("--type Record128", "--mode dynamic", "--trials 81", "--create 1"):
            self.assertFalse(parse(shlex.split(args))[0].official)

    def test_diagnostic_limits(self):
        for profile, cap in (("standard", 10000), ("extended", 30000)):
            argv = ["--profile", profile]
            args, plan = parse(argv)
            self.assertEqual(plan["Block64", 1][1:], (cap,) * 5)
            self.assertEqual(plan["Block65536", 1][1:], (976,) * 5)
            self.assertEqual(plan["Block1048576", 2][1:], (101,) * 5)
            for mode in ("static", "dynamic", "both"):
                self.assertEqual(max(expected_calls(plan, mode).values()), cap)
            _, custom = parse(argv + ["--calls", "80000", "--set", "70000", "--get", "17",
                                      "--size", "4:serialize=90000",
                                      "--type-calls", "Record1:deserialize=60000"])
            self.assertEqual(custom["Record1", 2], (4, cap, 17, cap, cap, cap))
            with patch.dict(os.environ, {"BENCH_PRESET": profile, "BENCH_SUITE": "both-vendors"}, clear=True):
                self.assertEqual(parse([], ci=True)[1], plan)

    def test_independent_counts_and_wire_sizes(self):
        args, plan = parse(shlex.split("--type Record128,Telemetry --set 31 --get 9 --serialize 27 "
                                       "--deserialize 17 --create 55 --trials 3 --size 1-20=42 "
                                       "--size 13:deserialize=7 --size 512:serialize=19"))
        self.assertEqual(args.trials, 3)
        self.assertEqual(plan["Record128", 1], (512, 31, 9, 19, 17, 55))
        self.assertEqual(plan["Telemetry", 1], (17, 42, 42, 42, 42, 42))
        self.assertEqual(plan["Telemetry", 2], (13, 42, 42, 42, 7, 42))
        self.assertEqual(len(encode(plan).splitlines()), 4)

    def test_equal_size_types_and_specificity(self):
        args, plan = parse(shlex.split(
            "--type GnssFix,SparseReadings,OffsetReadings --calls 123 --serialize 456 "
            "--type-calls GnssFix:serialize=17 --type-calls GnssFix=18 "
            "--type-calls SparseReadings:set=19 --size 16=22 --size 16:serialize=23"))
        self.assertFalse(args.official)
        for version in (1, 2):
            self.assertEqual(plan["GnssFix", version], (16, 18, 18, 17, 18, 18))
            self.assertEqual(plan["SparseReadings", version], (16, 19, 22, 23, 22, 22))
            self.assertEqual(plan["OffsetReadings", version], (16, 22, 22, 23, 22, 22))
        self.assertFalse(parse(["--type-calls", "Record128=100000"])[0].official)

    def test_namespaced_type_and_local_bundle(self):
        name = "UMAA::SA::DateTimeStatus::DateTimeReportType"
        args, plan = parse(["--type", name, "--type-calls", name + "=123",
                            "--type-calls", name + ":serialize=52", "--repeat", "5",
                            "--bundle", "build files/vendor-build-Windows.zip"])
        self.assertEqual((args.trials, args.bundle), (5, Path("build files/vendor-build-Windows.zip")))
        self.assertEqual(plan[name, 1], (44, 123, 123, 52, 123, 123))
        self.assertEqual(plan[name, 2], (56, 123, 123, 52, 123, 123))

    def test_effective_preview(self):
        args, plan = parse(shlex.split(
            "--type Telemetry,TrackData37 --mode dynamic --repeat 2 --calls 30 "
            "--size 13:set=40 --size 17:set=300 --size 13:create=50 --size 17:create=600 "
            "--type-calls TrackData:create=44 --type-calls TrackData37:deserialize=111"))
        rows = preview(args, plan).splitlines()[2:]
        self.assertIn("dynamic Telemetry - 17/13 set_fields 300 600 1200", rows)
        self.assertIn("dynamic Telemetry - 17/13 create_data 600 1200 2400", rows)
        self.assertIn("dynamic TrackData - 84 create_data 44 88 176", rows)
        self.assertIn("dynamic TrackData37 2 824 deserialize 111 222 444", rows)
        self.assertFalse(any("get_fields" in row or "TrackData37 - 972/824 create_data" in row
                             or "TrackData0" in row or "static" in row for row in rows))
        self.assertEqual(len(preview(*parse([])).splitlines()[2:]), 404)

    def test_dynamic_history_only(self):
        args, plan = parse(shlex.split("--mode dynamic --type TrackData37 --size 84:create=3 "
                                       "--size 824:serialize=13 --calls 19 --size 972:set=28"))
        expected = expected_calls(plan, args.mode)
        self.assertEqual(expected["dynamic", "TrackData", 0, "create_data", "xtypes_dynamic"], 3)
        self.assertEqual(expected["dynamic", "TrackData37", 0, "set_fields", "xtypes_modern"], 28)
        self.assertEqual(expected["dynamic", "TrackData37", 2, "serialize", "xtypes_modern"], 13)
        self.assertEqual({k[1] for k in expected}, {"TrackData", "TrackData37"})
        self.assertEqual({k[0] for k in expected}, {"dynamic"})

    def test_positive_count_and_selector_validation(self):
        for text in ("--type Other", "--type TrackData-0,TrackData", "--trials 0",
                     "--calls -1", "--serialize 0", "--create 100000001", "--input 3 --set 4",
                     "--size 512-1=5", "--size 1-512=3 --size 512=4", "--size 1-512:foo=4",
                     "--type Block64 --size 512=2", "--type Block64 --get 10",
                     "--trials 2 --repeat 3", "--type-calls Record128:serialize=0",
                     "--type-calls Block64:other=50", "--type-calls Block64:get=10",
                     "--type Record8 --type-calls Record9=3", "--type-calls PositionData:create=4",
                     "--type-calls TrackData37:create=3", "--mode static --type-calls GnssFix:get=3",
                     "--type-calls TrackData37=5 --type-calls TrackData-37=4",
                     "--type-calls TrackData:set=9 --type-calls TrackData-37:set=10",
                     "--mode dynamic --type PositionData", "--mode static --create 1"):
            with self.subTest(text=text), redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                parse(shlex.split(text))

    def test_ci_is_data_only(self):
        with patch.dict(os.environ, BENCH_PRESET="quick", BENCH_TRIALS="11",
                        BENCH_SUITE="both-vendors", BENCH_ARGS="--mode static --type Block64"):
            self.assertEqual(parse([], True)[0].trials, 11)
            for text in ("--output /tmp/forbidden", "--dry-run", "--help", "--trials 3",
                         "--repeat 5", "--bundle foo.tar.gz",
                         "--type Record1;echo", "--ci-run"):
                with patch.dict(os.environ, BENCH_ARGS=text), redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                    parse([], True)
            with patch.dict(os.environ, BENCH_SUITE="release-vendors"), redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                parse([], True)

    def test_unchanged_pair_order(self):
        for i in range(80):
            static = list(static_order(i))
            self.assertEqual(len(static), 8)
            first = CURRENT if bool(i % 2) != bool((i % 8) >= 4) else BEFORE
            self.assertEqual([p for p, _ in static[::2]], [first]*4)
            for j in range(0, 8, 2):
                (a, left), (b, right) = static[j:j+2]
                self.assertNotEqual(a, b)
                self.assertEqual(left == right, left.stem in ("static_FAST", "static_CYCLONE"))
            self.assertEqual(list(dynamic_order(i + 1))[0][0], BEFORE if i % 4 in (0, 3) else CURRENT)


if __name__ == "__main__":
    unittest.main()
