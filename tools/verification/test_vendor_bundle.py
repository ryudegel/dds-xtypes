# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check build exports without compiling or running vendor software."""
import hashlib
import json
import os
from pathlib import Path
import tarfile
import tempfile
import unittest
from unittest.mock import patch

import driver_cache
from vendor_bundle import bundle, IDL, JAR
from vendor_cache import digest, record


def write(path, data=b"fixture"):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    path.chmod(0o755)
    return path


class BundleTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(temp.name)
        self.sdk = Path.cwd() / "vendor-install"
        env = patch.dict(os.environ, RUNNER_TEMP=str(Path.cwd()), CMAKE_PREFIX_PATH=str(self.sdk),
                         VCPKG_INSTALLATION_ROOT="vcpkg")
        env.start()
        self.addCleanup(env.stop)
        self.library = write(self.sdk / "lib/libdds.so.1")
        for name in ("revisions.txt", "_fastdds/LICENSE", "_fastdds/.git/config",
                     "_fastgen/secret", "build/CMakeCache.txt", "comparison.csv", ".env"):
            write(Path(name))
        write(JAR)
        write(IDL)

    def prepare(self, system):
        os.environ["RUNNER_OS"] = system
        windows = system == "Windows"
        suffix = ".exe" if windows else ""
        ext = [write(Path("build-static/benchmarks/vendors") / f"static_{name}{suffix}")
               for name in ("FAST", "CYCLONE")]
        for name, paths in (("sdk", [self.sdk]), ("generator", [JAR]), ("static", ext)):
            record(system.lower() + "-" + name, "key", paths)
        for path in driver_cache.programs(windows):
            write(path)
        if not windows:
            write(Path("build/alloc.so"))

    def check(self, system):
        self.prepare(system)
        bundle()
        path = Path(f"vendor-build-{system}.tar.gz")
        self.assertEqual(Path(str(path) + ".sha256").read_text(), f"{digest(path)}  {path.name}\n")
        with tarfile.open(path) as tar:
            names = set(tar.getnames())
            self.assertEqual(sum("/benchmarks/vendors/" in n and not n.endswith(".dll") for n in names), 8)
            self.assertTrue({JAR.as_posix(), IDL.as_posix(), "revisions.txt", "licenses/_fastdds/LICENSE",
                             "vendor-install/lib/libdds.so.1"}.issubset(names))
            self.assertFalse(any(n.startswith(("_fastdds/", ".env", "comparison", "build/CMake"))
                                 or "secret" in n for n in names))
            for row in tar.extractfile("SHA256SUMS").read().decode().splitlines():
                expected, name = row.split("  ")
                self.assertEqual(hashlib.sha256(tar.extractfile(name).read()).hexdigest(), expected)
            return names, json.load(tar.extractfile("SYMLINKS.json"))

    @unittest.skipUnless(os.name == "posix", "Requires Unix symlinks and execute bits")
    def test_linux(self):
        self.library.with_suffix("").symlink_to(self.library)
        names, links = self.check("Linux")
        self.assertIn("build/alloc.so", names)
        self.assertEqual(links, {"vendor-install/lib/libdds.so": "libdds.so.1"})

    def test_windows(self):
        write(Path("vcpkg/installed/x64-windows/bin/libssl.dll"))
        write(Path("before-dynamic/benchmarks/vendors/dependency.dll"))
        names, links = self.check("Windows")
        self.assertFalse(links)
        self.assertIn("before-dynamic/benchmarks/vendors/dependency.dll", names)
        self.assertIn("vcpkg/bin/libssl.dll", names)

    def test_no_credentials(self):
        write(self.sdk / ".env")
        self.prepare("Windows")
        with self.assertRaises(ValueError):
            bundle()
        self.assertFalse(list(Path(".").glob("vendor-build-*")))


if __name__ == "__main__":
    unittest.main()
