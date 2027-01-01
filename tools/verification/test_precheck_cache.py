# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Cold, warm and damaged precheck output sets without a compiler."""
import os
from pathlib import Path
import shutil
import tempfile
import unittest

import precheck_cache as cache


class PrecheckTest(unittest.TestCase):
    def setUp(self):
        self.workflow = cache.WORKFLOW.read_text()
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(tmp.name)

    def build(self, job):
        programs, data = cache.outputs(job)
        for name in programs | data:
            path = cache.BUILD / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(b"fixture")
            path.chmod(0o755 if name in programs else 0o644)
        (cache.BUILD / "stale.xml").touch()
        cache.stage(job, "exact")
        shutil.rmtree(cache.BUILD)

    def test_round_trip(self):
        for job, count in (("idlgen", 10), ("shapes", 1)):
            self.assertFalse(cache.restore(job, "exact"))
            self.build(job)
            self.assertTrue(cache.restore(job, "exact"))
            self.assertEqual(len(cache.outputs(job)[0]), count)
            self.assertEqual(cache.inventory(cache.BUILD, job, "exact"),
                             cache.inventory(cache.CACHE, job, "exact"))
            self.assertFalse((cache.BUILD / "stale.xml").exists())
            shutil.rmtree(cache.BUILD)
            shutil.rmtree(cache.CACHE)

    def test_reject_before_install(self):
        self.build("idlgen")
        self.assertFalse(cache.restore("idlgen", "wrong"))
        file = cache.CACHE / "tools/codegen/python/modern/Device.hpp"
        file.write_bytes(b"changed")
        self.assertFalse(cache.restore("idlgen", "exact"))
        file.unlink()
        self.assertFalse(cache.restore("idlgen", "exact"))
        file.symlink_to("Telemetry.xml")
        self.assertFalse(cache.restore("idlgen", "exact"))
        self.assertFalse(cache.BUILD.exists())

    def test_reject_bad_program_or_index(self):
        self.build("shapes")
        exe = cache.CACHE / "omg_shapes_test"
        exe.chmod(0o644)
        self.assertFalse(cache.restore("shapes", "exact"))
        exe.chmod(0o755)
        (cache.CACHE / "index.json").write_text("{}")
        self.assertFalse(cache.restore("shapes", "exact"))
        self.assertFalse(cache.BUILD.exists())

    def test_inputs(self):
        def signature(path, workflow=self.workflow):
            tree = b"100644 blob id\t" + path + b"\0"
            return cache.source_key("idlgen", tree, workflow)
        base = signature(b"notes.md")
        self.assertEqual(signature(bytes(cache.WORKFLOW), self.workflow.replace(
            "run_attempt == 45", "run_attempt == 46")), base)
        self.assertNotEqual(signature(b"notes.md", self.workflow.replace(
            "DDS_CDR_PORTABLE_ONLY=ON", "DDS_CDR_PORTABLE_ONLY=OFF")), base)
        for name in (b"src/engine.cpp", b"tools/codegen/idl_model.py",
                     b"tests/idlgen/shared/Types.idl", b"tests/consumer.cpp", b"CMakeLists.txt"):
            self.assertNotEqual(signature(name), base)


if __name__ == "__main__":
    unittest.main()
