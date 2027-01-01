# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Offline checks for archive selection, permissions, integrity and fallback."""
import hashlib
import os
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import ci_artifact as ci
import precheck_artifact as pre
import precheck_cache as cache
import vendor_artifact as vendor
from vendor_cache import record, manifest


class ArchiveTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.addCleanup(os.chdir, Path.cwd())
        os.chdir(tmp.name)

    def test_only_prior_main_verification(self):
        src = dict(id=5, head_branch="main", head_repository_id=3, head_sha="sha")
        item = dict(name="name", expired=False, workflow_run=src, id=11, digest="sha256:abc")
        run = dict(path=".github/workflows/" + ci.WORKFLOW, event="workflow_run",
                   head_branch="main", head_sha="sha", head_repository={"full_name": ci.REPO}, run_number=4)
        with patch.dict(os.environ, GITHUB_REPOSITORY_ID="3", GITHUB_RUN_ID="6"):
            for override in (dict(head_branch="other"), dict(id=6), dict(head_repository_id=9)):
                with patch.object(ci, "query", return_value={"artifacts": [dict(item, workflow_run=dict(src, **override))]}):
                    self.assertIsNone(ci.latest("name"))
            for event in ("pull_request", "workflow_run"):
                with patch.object(ci, "query", side_effect=[{"artifacts": [item]}, dict(run, event=event)]):
                    self.assertEqual(ci.latest("name"), None if event == "pull_request" else (4, 11, "abc"))

    def test_round_trip_and_reject_wrong_key(self):
        for job in ("shapes", "idlgen"):
            programs, data = cache.outputs(job)
            for name in programs | data:
                path = cache.BUILD / name
                path.parent.mkdir(exist_ok=True, parents=True)
                path.write_bytes(b"test")
                path.chmod(0o755 if name in programs else 0o644)
            cache.stage(job, "identity")
            shutil.make_archive("outputs", "zip", cache.CACHE)
            shutil.rmtree(cache.CACHE)
            shutil.rmtree(cache.BUILD)
            with self.assertRaises(ValueError):
                pre.extract("outputs.zip", job, "stale")
            pre.extract("outputs.zip", job, "identity")
            self.assertTrue(cache.restore(job, "identity"))
            self.assertTrue(all(os.access(cache.BUILD / name, os.X_OK) for name in programs))
            shutil.rmtree(cache.CACHE)
            shutil.rmtree(cache.BUILD)

    def test_missing_generated_output(self):
        with zipfile.ZipFile("bad.zip", "w") as out:
            out.writestr("../not-authorized", "bad")
        with self.assertRaises(ValueError):
            pre.headers("bad.zip")
        self.assertFalse(cache.BUILD.exists())

    def test_external_codec_partial_corruption(self):
        root = Path("bundle")
        paths = [Path("a"), Path("b")]
        for path in paths:
            path.write_bytes(b"example")
        name = vendor.PREFIX + "-static"
        record(name, "key", paths)
        (root / "manifests").mkdir(parents=True)
        shutil.move(manifest(name), root / "manifests")
        for path in paths:
            shutil.move(path, root)
        self.assertFalse(vendor.install(root, "static", "other", paths))
        (root / "b").write_bytes(b"changed")
        with self.assertRaises(ValueError):
            vendor.install(root, "static", "key", paths)
        self.assertFalse(any(path.exists() for path in paths))

    def test_bad_zip_digest(self):
        def fake_download(*args, **kwargs):
            kwargs["stdout"].write(b"bad")
        with patch.dict(os.environ, RUNNER_TEMP="."), patch.object(ci.subprocess, "run", fake_download):
            with self.assertRaises(ValueError):
                ci.download(96, 1, hashlib.sha256(b"good").hexdigest())


if __name__ == "__main__":
    unittest.main()
