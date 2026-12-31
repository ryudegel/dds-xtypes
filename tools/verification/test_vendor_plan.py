"""Exercise command expansion and scheduling without running vendor builds."""
from collections import Counter
from contextlib import redirect_stderr
import io
import os
import shlex
import unittest
from unittest.mock import patch

from vendor_bench import BEFORE, CURRENT, dynamic_order, static_order
from vendor_plan import parse, encode
from vendor_subset import expected_calls


class PlanTest(unittest.TestCase):
    def test_presets_and_default_contract(self):
        for preset, n in (("quick", 8), ("standard", 16), ("extended", 40), ("release", 80)):
            args, plan = parse(["--profile", preset])
            self.assertEqual((args.trials, args.official, len(plan)), (n, n == 80, 58))
            for size, *calls in plan.values():
                self.assertEqual(calls, [min(100000, max(101, 64000000 // size))] * 5)
            keys = {key[:4] for key in expected_calls(plan, "both")}
            self.assertEqual(Counter(k[0] for k in keys), dict(static=174, dynamic=212, typed=16, bare=2))
        self.assertTrue(parse([])[0].official)
        for args in ("--type Record128", "--mode dynamic", "--trials 81", "--create 1"):
            self.assertFalse(parse(shlex.split(args))[0].official)

    def test_independent_counts_and_wire_sizes(self):
        args, plan = parse(shlex.split("--type Record128,Telemetry --set 31 --get 9 --serialize 27 "
                                       "--deserialize 17 --create 55 --trials 3 --size 1-20=42 "
                                       "--size 13:deserialize=7 --size 512:serialize=19"))
        self.assertEqual(args.trials, 3)
        self.assertEqual(plan["Record128", 1], (512, 31, 9, 19, 17, 55))
        self.assertEqual(plan["Telemetry", 1], (17, 42, 42, 42, 42, 42))
        self.assertEqual(plan["Telemetry", 2], (13, 42, 42, 42, 7, 42))
        self.assertEqual(len(encode(plan).splitlines()), 4)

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
                     "--mode dynamic --type PositionData", "--mode static --create 1"):
            with self.subTest(text=text), redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
                parse(shlex.split(text))

    def test_ci_is_data_only(self):
        with patch.dict(os.environ, BENCH_PRESET="quick", BENCH_TRIALS="11",
                        BENCH_SUITE="both-vendors", BENCH_ARGS="--mode static --type Block64"):
            self.assertEqual(parse([], True)[0].trials, 11)
            for text in ("--output /tmp/forbidden", "--dry-run", "--help", "--trials 3",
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
