# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise selected coverage and malformed pair detection without invoking a vendor."""
import csv
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from vendor_subset import check_bodies, expected_calls, expected_body, static_apis, summarize, trial


class SubsetTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.folders = (self.root / "paired", self.root)
        self.folders[0].mkdir()
        self.plan = {("Record1", v): (4, 9, 17, 100+v, 250+v, 1000) for v in (1, 2)}

    def make_static(self, trials):
        for folder in self.folders:
            with (folder / "probes.csv").open("w") as probes:
                for i in range(trials):
                    with (folder / f"static-{i}.csv").open("w") as stream:
                        for v in (1, 2):
                            for api, ns in zip(static_apis("Record1", v), (89, 95, 100, 90)):
                                value = ns + 2*i
                                print(api, "Record1", v, 4, value, value, value, 9,
                                      100+v, 250+v, sep=",", file=stream)
                                for phase in ("set_fields", "serialize", "deserialize"):
                                    for policy in (("reuse", "fresh") if phase == "serialize" else ("reuse",)):
                                        print("static", "Record1", api, v, phase, policy, 0, 10,
                                              sep=",", file=probes)

    def test_wire_and_size(self):
        sizes = {key: row[0] for key, row in self.plan.items()}
        for folder in self.folders:
            for v in (1, 2):
                for api in static_apis("Record1", v):
                    path = folder / f"{api}-Record1-{v}.bin"
                    path.write_bytes(expected_body("Record1", v))
        check_bodies(self.root, {"Record1"}, sizes)
        path.write_bytes(b"bad!")
        with self.assertRaises(ValueError):
            check_bodies(self.root, {"Record1"}, sizes)

    def test_two_pairs(self):
        self.make_static(2)
        summarize(self.root, self.plan, "static", 2, "Windows")
        with (self.root / "vendor-Windows.csv").open() as stream:
            rows = list(csv.DictReader(stream))
        self.assertEqual(len(rows), 6)
        for row in rows:
            self.assertEqual(row["best_class"], "similar")
            self.assertEqual(row["fastdds_class"], "win")
            self.assertEqual(row["traditional_after_ns"], "90")
            self.assertEqual(row["traditional_after_mad_ns"], "1")
        path = self.root / "paired" / "static-1.csv"
        saved = path.read_text()
        for bad in (saved.replace(",101,", ",99,"), saved.replace(",91,", ",nan,"),
                    saved + saved.splitlines(True)[0], saved.split("\n", 1)[1]):
            path.write_text(bad)
            with self.assertRaises(ValueError):
                summarize(self.root, self.plan, "static", 2, "Windows")

    def test_single_pair_and_probe_counts(self):
        self.make_static(1)
        summarize(self.root, self.plan, "static", 1, "Windows")
        with (self.root / "vendor-Windows.csv").open() as stream:
            self.assertEqual(next(csv.DictReader(stream))["modern_after_mad_ns"], "")
        with (self.root / "probes.csv").open("a") as stream:
            print("static,Record1,Traditional,1,serialize,fresh,10,20", file=stream)
        with self.assertRaises(ValueError):
            summarize(self.root, self.plan, "static", 1, "Windows")

    def test_track_setup_typed_and_bare(self):
        for v in (1, 2):
            self.plan["TrackData", v] = (84, 2, 2, 2, 2, 9+v)
            self.plan["TrackData-37", v] = (84+37*(28-4*v), v, 2, 5, 7, 9)
            self.plan["Block1048576", v] = (1048576, 4, 7, 77, 12, 13)
        calls = expected_calls(self.plan, "dynamic")
        self.assertEqual(calls["typed", "Record1", 0, "get_fields", "cyclone_idlc"], 17)
        self.assertEqual(calls["bare", "Block1048576", 2, "serialize", "xtypes_body"], 77)
        self.assertEqual(calls["dynamic", "TrackData", 0, "create_data", "xtypes_modern"], 11)
        self.assertEqual(calls["dynamic", "TrackData37", 0, "set_fields", "xtypes_dynamic"], 2)
        self.assertFalse(any(k[1] == "TrackData0" or k[0] == "static" for k in calls))

    def test_limited_umaa_support(self):
        name = "UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType"
        plan = {(name, v): (52 if v == 1 else 64, 8, 8, 7, 6, 5) for v in (1, 2)}
        self.assertNotIn("Cyclone", static_apis(name, 1))
        self.assertIn("Cyclone", static_apis(name, 2))
        expected = expected_calls(plan, "dynamic")
        path = self.root / "access-1.csv"
        with path.open("w") as stream:
            print("sample,api,phase,samples,mean_ns", file=stream)
            for (_, label, v, op, api), calls in expected.items():
                if api != "fastdds_dynamic":
                    phase = op + (f"_xcdr{v}" if v else "")
                    print(label, api, phase, calls, 73, sep=",", file=stream)
            print(name, "fastdds_dynamic", "unsupported_type", 0, "", sep=",", file=stream)
        trial(self.root, 0, "dynamic", plan, expected)
        path.write_text(path.read_text().replace("unsupported_type", "unsupported_fields"))
        with self.assertRaises(ValueError):
            trial(self.root, 0, "dynamic", plan, expected)


if __name__ == "__main__":
    unittest.main()
