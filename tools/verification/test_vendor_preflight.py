# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Cover trusted package restoration and missing transitive dependencies."""
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import vendor_debs
import vendor_preflight


class PreflightTest(unittest.TestCase):
    def test_ldd_reports_missing_even_on_zero_exit(self):
        results = [subprocess.CompletedProcess([], 0, "ok", ""),
                   subprocess.CompletedProcess([], 0, "foo.so => not found", "")]
        with patch.object(subprocess, "run", side_effect=results):
            with self.assertRaisesRegex(ValueError, "dynamic: foo.so"):
                vendor_preflight.linux(["static", "dynamic"], {})

    def test_ldd_propagates_loader_errors(self):
        with patch.object(subprocess, "run", return_value=subprocess.CompletedProcess([], 1, "", "error")):
            with self.assertRaisesRegex(ValueError, "error"):
                vendor_preflight.linux(["invalid"], {})

    def test_restore_only_apt_verified_content(self):
        def download(cmd, stdout, check):
            with zipfile.ZipFile(stdout, "w") as z:
                z.writestr("test.deb", b"package")
        listing = {"artifacts": [{"name": vendor_debs.NAME, "id": 1,
                                  "expired": False, "size_in_bytes": 512}]}
        with tempfile.TemporaryDirectory() as root, patch.object(
                subprocess, "check_output", return_value=json.dumps(listing)), patch.object(
                subprocess, "run", side_effect=download):
            folder = Path(root) / "debs"
            folder.mkdir()
            self.assertFalse(vendor_debs.restore(folder, {"test.deb": "bad"}))
            self.assertFalse(list(folder.iterdir()))
            self.assertTrue(vendor_debs.restore(folder, {"test.deb": hashlib.sha256(b"package").hexdigest()}))
            self.assertEqual((folder / "test.deb").read_bytes(), b"package")

    def test_windows_missing_transitive_dependency(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dump = root / "VC/Tools/MSVC/1/bin/Hostx64/x64/dumpbin.exe"
            dump.parent.mkdir(parents=True)
            dump.touch()
            (root / "first.dll").touch()
            env = {"SystemRoot": tmp, "ProgramFiles(x86)": tmp, "PATH": tmp}
            with patch.object(subprocess, "check_output", side_effect=[
                    tmp, "  first.dll\n", "  missing.dll\n"]):
                with self.assertRaisesRegex(ValueError, "missing.dll"):
                    vendor_preflight.windows([root / "driver.exe"], env)

    def test_windows_copied_environment_is_uppercase(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            dump = root / "VC/Tools/MSVC/1/bin/Hostx64/x64/dumpbin.exe"
            dump.parent.mkdir(parents=True)
            dump.touch()
            env = {"SYSTEMROOT": tmp, "PROGRAMFILES(X86)": tmp, "PATH": tmp}
            with patch.object(subprocess, "check_output", side_effect=[tmp, ""]) as run:
                vendor_preflight.windows([root / "driver.exe"], env)
                self.assertEqual(run.call_args.args[0][0], dump)
