# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise cache validation with temporary files only, without vendor builds."""
from contextlib import redirect_stderr
from io import StringIO
import os
from pathlib import Path
import tempfile
import unittest

from vendor_cache import manifest, record, verify


class VendorCacheTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(temp.name)
        self.sdk = Path("vendor-install")
        self.library = self.sdk / "lib" / "libddsc.so.1"
        self.library.parent.mkdir(parents=True)
        self.library.write_bytes(b"original")

    def assertRejected(self, name, key, paths):
        with redirect_stderr(StringIO()):
            self.assertFalse(verify(name, key, paths))

    def test_sdk(self):
        args = ("sdk", "sdk-abi-1", [self.sdk])
        record(*args)
        self.assertTrue(verify(*args))
        self.assertRejected("sdk", "sdk-abi-2", [self.sdk])
        extra = self.sdk / "stale.dll"
        extra.write_bytes(b"unexpected")
        self.assertRejected(*args)
        extra.unlink()
        self.library.write_bytes(b"modified")
        self.assertRejected(*args)
        self.library.unlink()
        self.assertRejected(*args)

    def test_generator_and_static_pair(self):
        jar = Path("fastddsgen.jar")
        pair = [Path("static_FAST.exe"), Path("static_CYCLONE.exe")]
        for name, paths in [("generator", [jar]), ("static", pair)]:
            with self.subTest(name=name):
                for path in paths:
                    path.write_bytes(path.name.encode())
                record(name, "build-key", paths)
                self.assertTrue(verify(name, "build-key", paths))
                self.assertRejected(name, "another-key", paths)
                for path in paths:
                    path.write_bytes(b"changed")
                    self.assertRejected(name, "build-key", paths)
                    path.unlink()
                    self.assertRejected(name, "build-key", paths)
                    path.write_bytes(path.name.encode())
        self.assertRejected("static", "build-key", pair[:1])
        self.assertRejected("static", "build-key", pair + [jar])
        jar.write_bytes(b"")
        with self.assertRaises(ValueError):
            record("generator", "build-key", [jar])

    def test_missing_or_corrupt_manifest(self):
        args = ("sdk", "sdk-abi-1", [self.sdk])
        self.assertRejected(*args)
        record(*args)
        manifest("sdk").write_bytes(b"{")
        self.assertRejected(*args)

    def test_library_links(self):
        link = self.library.with_name("libddsc.so")
        alias = self.library.with_name("libddsc.so.2")
        alias.write_bytes(self.library.read_bytes())
        try:
            link.symlink_to(self.library.name)
        except (NotImplementedError, OSError) as exc:
            self.skipTest(f"Cannot create symlinks on this runner: {exc}")
        args = ("sdk", "sdk-abi-1", [self.sdk])
        record(*args)
        self.assertTrue(verify(*args))
        link.unlink()
        link.symlink_to(alias.name)
        self.assertRejected(*args)
        link.unlink()
        external = Path("outside.dll").absolute()
        external.write_bytes(self.library.read_bytes())
        link.symlink_to(external)
        self.assertRejected(*args)
        with self.assertRaises(ValueError):
            record(*args)

    @unittest.skipUnless(os.name == "posix", "Requires Unix execute permissions")
    def test_executable_bits(self):
        self.library.chmod(0o755)
        args = ("sdk", "sdk-abi-1", [self.sdk])
        record(*args)
        self.assertTrue(verify(*args))
        self.library.chmod(0o644)
        self.assertRejected(*args)


if __name__ == "__main__":
    unittest.main()
