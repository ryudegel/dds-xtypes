# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Budget, cache identity, runtime controls and memory evidence."""
from pathlib import Path
import unittest
from unittest.mock import patch

import quick_replay as replay
import vendor_plan
from vendor_subset import expected_calls


class QuickTest(unittest.TestCase):
    def test_budget_and_coverage(self):
        args, small = vendor_plan.parse(["--profile", "quick"])
        full = vendor_plan.parse(["--profile", "release"])[1]
        before = expected_calls(full, "both")
        after = expected_calls(small, "both")
        self.assertEqual(before.keys(), after.keys())
        self.assertEqual(len({k[:4] for k in after}), 404)
        self.assertEqual(args.trials, 8)
        self.assertFalse(args.official)
        self.assertLess(sum(after.values()) * 70, sum(before.values()))
        self.assertEqual(sum(after.values()) * 16, 16799136)

    def test_standard_replay(self):
        with patch.dict(replay.os.environ, BENCH_PRESET="standard", BENCH_SUITE="quick-replay",
                        BENCH_ARGS="", BENCH_TRIALS="", BENCH_UMAA="ON"), patch.object(
                replay.vendor_bench, "session"), patch.object(replay.vendor_bench, "run") as measure:
            replay.run()
            args, plan = measure.call_args.args[:2]
            self.assertEqual(args.trials, 16)
            self.assertFalse(args.official)
            self.assertEqual(plan, vendor_plan.parse(["--profile", "standard"])[1])
            self.assertEqual(max(expected_calls(plan, "both").values()), 10000)
            self.assertEqual(len({k[:4] for k in expected_calls(plan, "both")}), 404)
            measure.assert_called_once()
            measure.reset_mock()
            replay.os.environ["BENCH_PRESET"] = "extended"
            replay.run()
            extended, plan = measure.call_args.args[:2]
            self.assertEqual(extended.trials, 40)
            self.assertEqual(max(expected_calls(plan, "both").values()), 30000)
            replay.os.environ["BENCH_PRESET"] = "release"
            with self.assertRaises(ValueError):
                replay.run()
            measure.assert_called_once()

    def test_explicit_counts_still_win(self):
        _, plan = vendor_plan.parse(["--profile", "quick", "--calls", "945", "--set", "708",
                                     "--size", "64=152", "--type-calls", "Block64:deserialize=371"])
        self.assertEqual(plan["Block64", 2], (64, 152, 152, 152, 371, 152))
        self.assertEqual(plan["Record1", 1], (4, 708, 945, 945, 945, 945))

    def test_wrong_core(self):
        with patch.dict(replay.os.environ, CORE_SHA="new"), patch.object(
                replay.vendor_bench, "revisions", return_value={"CORE_SHA": "old"}):
            with self.assertRaisesRegex(ValueError, "CORE_SHA"):
                replay.validate(Path("."))

    def test_trace_identity_and_counts(self):
        trace = "".join(f"- {label} · Block64 XCDR2 · 100008 calls including warm-up · minimum loads/byte 100008, stores/byte 100008\n"
                        for label in ("Traditional", "Modern"))
        refs = "a  t\nb  m\nc  benchmarks/vendors/check_block64.py\n"
        binary = {"t": "a", "m": "b"}
        self.assertTrue(replay.verified_audit(trace, refs, binary, "c"))
        self.assertFalse(replay.verified_audit(trace, refs, binary, "d"))
        self.assertFalse(replay.verified_audit(trace, refs, {"m": "changed"}, "c"))
        self.assertFalse(replay.verified_audit(trace.replace("100008,", "9999,"), refs, binary, "c"))
        self.assertFalse(replay.verified_audit(trace.splitlines()[0], refs, binary, "c"))


if __name__ == "__main__":
    unittest.main()
