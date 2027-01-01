# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Round-trip real exporter output. Never execute the fixture files."""
import json
import os
from pathlib import Path
import tarfile
import unittest
import zipfile

import test_vendor_bundle as fixture
from vendor_bundle import bundle
from vendor_cache import digest
from vendor_runtime import open_bundle, valid_name


class RuntimeTest(unittest.TestCase):
    # Share the exporter's isolated temporary checkout and fake build inputs.
    setUp = fixture.BundleTest.setUp
    prepare = fixture.BundleTest.prepare

    def make(self, system):
        self.prepare(system)
        bundle()
        return Path(f"vendor-build-{system}.tar.gz")

    @unittest.skipUnless(os.name == "posix", "Requires Linux links")
    def test_linux_round_trip(self):
        self.library.with_suffix("").symlink_to(self.library)
        self.library.with_name("copy.so").hardlink_to(self.library)
        path = self.make("Linux")
        with open_bundle(path, "Linux") as root:
            self.assertTrue(root.is_absolute())
            self.assertTrue((root / "vendor-install/lib/libdds.so").is_symlink())
            self.assertEqual((root / "vendor-install/lib/libdds.so").read_bytes(), b"fixture")
            copy = root / "vendor-install/lib/copy.so"
            self.assertEqual(copy.read_bytes(), b"fixture")
            self.assertFalse(copy.samefile(root / "vendor-install/lib/libdds.so.1"))
            self.assertTrue(os.access(root / "build/alloc.so", os.X_OK))
            (root / "unlisted.dll").touch()
            with open_bundle(root, "Linux") as copied:
                self.assertFalse((copied / "unlisted.dll").exists())
                self.assertTrue((copied / "vendor-install/lib/libdds.so").is_symlink())
            self.assertTrue((root / "unlisted.dll").exists())
            (root / "build/alloc.so").write_bytes(b"broken")
            with self.assertRaisesRegex(ValueError, "checksum mismatch"):
                with open_bundle(root, "Linux"):
                    self.fail("corrupted binary accepted")
        self.assertFalse(root.exists())

    def test_windows_zip(self):
        fixture.write(Path("vcpkg/installed/x64-windows/bin/runtime.dll"))
        path = self.make("Windows")
        with zipfile.ZipFile("download.zip", "w") as archive:
            archive.write(path)
            archive.write(str(path) + ".sha256")
            archive.write("revisions.txt")
        with open_bundle("download.zip", "Windows") as root:
            self.assertTrue((root / "build/benchmarks/vendors/vendor_access.exe").is_file())
            self.assertEqual((root / "vcpkg/bin/runtime.dll").read_bytes(), b"fixture")
            with self.assertRaises(ValueError):
                with open_bundle(root, "Linux"):
                    self.fail("incompatible OS accepted")
        with self.assertRaises(ValueError):
            with open_bundle("download.zip", "Linux"):
                self.fail("incompatible OS accepted")
        with open_bundle(Path.cwd(), "Windows") as root:
            self.assertFalse((root / "_fastdds/.git/config").exists())
        path.write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError, "archive checksum"):
            with open_bundle(path, "Windows"):
                self.fail("damaged archive accepted")

    def test_unsafe_entries(self):
        for name in ("../bad", "/bad", "a/../bad", "x\\y", "x//y", "D:/bad", "x./y", "NUL"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                valid_name(name)
        path = Path("vendor-build-Linux.tar.gz")
        for kind, name in ((tarfile.REGTYPE, "../../outside"), (tarfile.LNKTYPE, "alias"),
                           (tarfile.FIFOTYPE, "pipe"), (tarfile.REGTYPE, "duplicate")):
            with tarfile.open(path, "w:gz") as archive:
                info = tarfile.TarInfo(name)
                info.type = kind
                if kind == tarfile.LNKTYPE:
                    info.linkname = "../outside"
                archive.addfile(info)
                if name == "duplicate":
                    archive.addfile(info)
            Path(str(path) + ".sha256").write_text(f"{digest(path)}  {path.name}\n")
            with self.subTest(kind=kind, name=name), self.assertRaises(ValueError):
                with open_bundle(path, "Linux"):
                    self.fail("invalid archive accepted")

    @unittest.skipUnless(os.name == "posix", "Requires Linux links")
    def test_rejects_outside_sdk(self):
        path = self.make("Linux")
        with open_bundle(path, "Linux") as root:
            name = "vendor-install/lib/libdds.so"
            target = "../../revisions.txt"
            (root / name).symlink_to(target)
            (root / "SYMLINKS.json").write_text(json.dumps({name: target}))
            with self.assertRaisesRegex(ValueError, "SDK link"):
                with open_bundle(root, "Linux"):
                    self.fail("outside-SDK link accepted")


if __name__ == "__main__":
    unittest.main()
