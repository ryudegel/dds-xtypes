# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise paired driver installation with synthetic files only."""
from contextlib import redirect_stderr
from io import StringIO
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import driver_cache as cache


class DriverCacheTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(temp.name)
        env = patch.dict(os.environ, RUNNER_OS="Linux", RUNNER_ARCH="X64",
                         ImageVersion="image", GITHUB_SHA="head", BASELINE_SHA="baseline",
                         CORE_SHA="core", BENCH_UMAA="ON", CMAKE_PREFIX_PATH="sdk",
                         GITHUB_OUTPUT="output", GITHUB_STEP_SUMMARY="summary")
        env.start()
        self.addCleanup(env.stop)
        for name in ("benchmarks/vendors/Telemetry.idl", ".vendor-cache/linux-sdk.json",
                     ".vendor-cache/linux-generator.json"):
            path = Path(name)
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"input")
        self.key = cache.cache_key()

    def test_build_inputs_only(self):
        with patch.dict(os.environ, XTYPES_TRIALS="8", XTYPES_BENCH_PLAN="custom"):
            self.assertEqual(cache.cache_key(), self.key)
        for variable in ("GITHUB_SHA", "BASELINE_SHA", "CORE_SHA", "ImageVersion", "RUNNER_ARCH"):
            with patch.dict(os.environ, {variable: "different"}):
                self.assertNotEqual(cache.cache_key(), self.key)
        for path in (Path("benchmarks/vendors/Telemetry.idl"), cache.manifest("linux-sdk"),
                     cache.manifest("linux-generator")):
            path.write_bytes(b"other")
            self.assertNotEqual(cache.cache_key(), self.key)
            path.write_bytes(b"input")

    def test_script_changes_preserve_native_inputs(self):
        entries = b"100644 blob base\tbenchmarks/binding_access.cpp\0"
        fixed = cache.native_inputs(entries)
        for name in (b".github/workflows/xtypes-standard-request.yml",
                     b".github/workflows/xtypes-desktop.yml", b"tools/verification/desktop.py",
                     b"tools/verification/desktop_pack.py",
                     b"tools/verification/vendor_plan.py", b"tools/verification/vendor_runtime.py",
                     b"NEXT_CHAT.ko.md", b"tools/verification/windows_vendor_trials.py"):
            self.assertEqual(cache.native_inputs(entries + b"100644 blob newer\t" + name), fixed)
        for name in (b".github/workflows/xtypes-vendor-job.yml", b"tools/verification/windows_vendor.py",
                     b"benchmarks/vendors/measurement_count.hpp", b"tools/idlgen.py", b"new.cpp"):
            self.assertNotEqual(cache.native_inputs(entries + b"100644 blob newer\t" + name), fixed)
        self.assertNotEqual(cache.native_inputs(entries.replace(b"base", b"new")), fixed)

    def test_dispatch_edits_keep_dcr924_driver_key(self):
        caller = b"\t.github/workflows/xtypes-r23-verification.yml\0"
        old = b"100644 blob 20b321afd822db556aa6a95915ef7d5fcf57f1e2" + caller
        windows = b"100644 blob windows\t.github/workflows/xtypes-windows-vendor.yml\0"
        import hashlib
        expected = hashlib.sha256((old + windows).rstrip(b"\0")).hexdigest()
        changed = b"100644 blob new" + caller + windows
        self.assertEqual(cache.native_inputs(changed), expected)
        self.assertNotEqual(cache.native_inputs(changed.replace(b"blob windows", b"blob flags")), expected)

    def test_legacy_build_is_exactly_matched(self):
        head = "c"*40
        tree = b"100644 blob a\tsrc/sample.cpp\0"
        with patch.object(cache, "FIRST_RUNTIME_INPUTS", cache.native_inputs(tree)), \
                patch.object(Path, "exists", return_value=True), \
                patch.object(cache.subprocess, "check_output", side_effect=[head, tree, head, tree + b"100644 blob a\tx.h", "wrong"]):
            self.assertEqual(cache.build_source(head), cache.FIRST_RUNTIME_SHA)
            self.assertNotEqual(cache.build_source(head), cache.FIRST_RUNTIME_SHA)
            with self.assertRaises(ValueError):
                cache.build_source(head)

    def stage(self, windows):
        paths = list(cache.programs(windows))
        self.assertEqual(len(paths), 6)
        if not windows:
            paths.append(Path("build/alloc.so"))
        if windows:
            paths.append(paths[-1].with_name("runtime.dll"))
        for p in paths:
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(p.as_posix().encode())
            p.chmod(0o755)
        cache.save(self.key, windows)
        for p in paths:
            p.unlink()
        return paths

    def test_windows_dll_and_independent_executables(self):
        for component in ("sdk", "generator"):
            cache.manifest("windows-" + component).write_bytes(b"input")
        os.environ["RUNNER_OS"] = "Windows"
        self.assertNotEqual(self.key, cache.cache_key())
        self.key = cache.cache_key()
        external = Path("build-static/benchmarks/vendors/static_FAST.exe")
        external.parent.mkdir(parents=True)
        external.write_bytes(b"external")
        paths = self.stage(True)
        self.assertFalse((cache.PAYLOAD / external).exists())
        self.assertTrue(cache.restore(self.key, True))
        for p in paths:
            self.assertEqual(p.read_bytes(), p.as_posix().encode())
        self.assertEqual(external.read_bytes(), b"external")

    def test_damaged_or_extra_files_never_installed(self):
        paths = self.stage(True)
        with redirect_stderr(StringIO()):
            self.assertFalse(cache.restore("other", True))
            extra = cache.PAYLOAD / paths[0].with_name("static_CYCLONE.exe")
            extra.write_bytes(b"extraneous")
            cache.INDEX.write_text(json.dumps(cache.describe(self.key, [cache.PAYLOAD])))
            self.assertFalse(cache.restore(self.key, True))
            extra.unlink()
            cache.INDEX.write_text(json.dumps(cache.describe(self.key, [cache.PAYLOAD])))
            dll = cache.PAYLOAD / paths[-1]
            dll.write_bytes(b"modified")
            self.assertFalse(cache.restore(self.key, True))
            dll.unlink()
            self.assertFalse(cache.restore(self.key, True))
        self.assertFalse(any(p.exists() for p in paths))

    @unittest.skipUnless(os.name == "posix", "Requires Unix execute permissions")
    def test_only_exact_hits_restore_executable_bits(self):
        paths = self.stage(False)
        os.environ.update(DRIVER_KEY=self.key, DRIVER_HIT="false")
        cache.main("restore")
        self.assertFalse(any(p.exists() for p in paths))
        exe = cache.PAYLOAD / paths[0]
        exe.chmod(0o644)
        with redirect_stderr(StringIO()):
            self.assertFalse(cache.restore(self.key, False))
        exe.chmod(0o755)
        os.environ["DRIVER_HIT"] = "true"
        cache.main("restore")
        self.assertTrue(all(os.access(p, os.X_OK) for p in paths))
        self.assertEqual(Path("output").read_text().splitlines(), ["reused=false", "reused=true"])


if __name__ == "__main__":
    unittest.main()
