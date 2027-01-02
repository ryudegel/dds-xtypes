# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check SDK evidence validation with synthetic inputs only."""
from pathlib import Path
import tempfile
import unittest

from sdk_original import APIS, verify_index, verify_public


class OriginalSdkTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.out = Path(temp.name)
        names = [f"Demo::T{i}" for i in range(397)]
        for fmt in ("idl", "xml"):
            (self.out / (fmt + ".txt")).write_text("file\t" + "\t".join(names))
        self.public = self.out / "public.csv"
        self.public.write_text("format,name,api,status\n" + "".join(
            f"{fmt},{name},{api},PASS\n" for fmt in ("idl", "xml") for name in names for api in APIS))
        (self.out / "manifest.txt").write_text("".join(f"T{i} struct path.idl\n" for i in range(858)))
        self.index = self.out / "index.csv"
        self.index.write_text("type,kind,expected,actual,path_ok,build_ok,lookup_median_ns\n" +
                              "".join(f"T{i},struct,path.idl,path.idl,1,1,12\n" for i in range(858)))
        self.times = self.out / "index-ms.csv"
        self.times.write_text("1.25\n" * 31)

    def test_complete(self):
        verify_public(self.out)
        verify_index(self.out)

    def test_wrong_public_api(self):
        self.public.write_text(self.public.read_text().replace("modern-uri", "traditional-uri", 1))
        with self.assertRaises(ValueError):
            verify_public(self.out)

    def test_failed_public_api(self):
        self.public.write_text(self.public.read_text().replace("PASS", "FAIL", 1))
        with self.assertRaises(ValueError):
            verify_public(self.out)

    def test_duplicate_declaration(self):
        self.index.write_text(self.index.read_text().replace("T0,", "T1,", 1))
        with self.assertRaises(ValueError):
            verify_index(self.out)

    def test_wrong_build(self):
        self.index.write_text(self.index.read_text().replace("1,1,12", "1,0,12", 1))
        with self.assertRaises(ValueError):
            verify_index(self.out)

    def test_missing_timing(self):
        self.times.write_text("1.25\n" * 30)
        with self.assertRaises(ValueError):
            verify_index(self.out)


if __name__ == "__main__":
    unittest.main()
