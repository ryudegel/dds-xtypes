# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Synthetic checks for the vendor report. No timing or vendor code runs here."""
import csv
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from vendor_precision import write_precision


class VendorPrecisionTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.control = self.root / "paired"
        self.control.mkdir()
        for path in (self.root, self.control):
            (path / "static-0.csv").write_text("XTypes,Block1048576,2,1048576,5,5,5,101\n")
            (path / "access-1.csv").write_text(
                "sample,api,phase,samples,mean_ns\nRecord128,xtypes_dynamic,serialize_xcdr2,100000,5\n")
        self.rows = []
        for i in range(1, 81):
            self.rows.extend([["static", "Block1048576", 2, op, "XTypes", i, 5, 5]
                              for op in ("set_fields", "serialize", "deserialize")])
            self.rows.append(["dynamic", "Record128", 2, "serialize", "xtypes_dynamic",
                              i, 5, 10 if i > 40 else 2])

    def report(self, rows):
        with (self.root / "comparison-trials.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow("mode name xcdr phase api trial before_ns after_ns".split())
            writer.writerows(rows)
        with patch.dict(os.environ, XTYPES_TRIALS="80"):
            write_precision(self.root)

    def test_complete(self):
        self.report(reversed(self.rows))
        with (self.root / "vendor-precision.csv").open(newline="") as stream:
            data = list(csv.DictReader(stream))
        self.assertEqual(8, len(data))
        self.assertEqual({"8080", "8000000"}, {r["timed_calls"] for r in data})
        self.assertEqual(1, sum(r["within_5pct"] == "0" for r in data))
        with (self.root / "vendor-precision-review.csv").open(newline="") as stream:
            row, = csv.DictReader(stream)
        self.assertEqual("after", row["side"])
        self.assertEqual(400, float(row["shift_pct"]))

    def test_invalid(self):
        for rows in (self.rows[1:], self.rows + self.rows[:1], self.rows[:-1] + [self.rows[-1][:-1] + ["nan"]]):
            with self.assertRaises(ValueError):
                self.report(rows)
        access = self.control / "access-1.csv"
        access.write_text(access.read_text().replace("100000", "3232"))
        with self.assertRaises(ValueError):
            self.report(self.rows)


if __name__ == "__main__":
    unittest.main()
