# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Fail closed before reserving the B56 and B57 runners."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import release_candidate as rc


class CandidateTest(unittest.TestCase):
    def setUp(self):
        self.env = dict(GITHUB_REF=rc.REF, GITHUB_EVENT_NAME="workflow_dispatch",
                        SOURCE_SHA="f"*40, GITHUB_SHA="f"*40, BENCH_PRESET="release",
                        BENCH_TRIALS="", BENCH_ARGS="", REQUESTED="full")
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.path = Path(tmp.name) / "evidence"

    def test_same_commit_separate_runs(self):
        for scope in ("full", "both-vendors"):
            rc.check_request(dict(self.env, REQUESTED=scope))

    def test_reject_unreviewed_request(self):
        for k, v in (("GITHUB_REF", rc.REF + "-other"), ("GITHUB_EVENT_NAME", "push"),
                     ("SOURCE_SHA", ""), ("SOURCE_SHA", "f"*8), ("GITHUB_SHA", "a"*40),
                     ("BENCH_PRESET", "standard"), ("BENCH_TRIALS", "80"),
                     ("BENCH_ARGS", "--mode static"), ("REQUESTED", "vendor-builds")):
            with self.subTest(k=k, v=v), self.assertRaises(ValueError):
                rc.check_request(dict(self.env, **{k: v}))

    def test_approved_trees_only(self):
        for expected in (rc.HEADERS, rc.B53_HEADERS):
            for actual in (rc.HEADERS, rc.B53_HEADERS):
                with patch.object(rc.subprocess, "check_output", side_effect=["x", rc.MANIFEST, actual]), \
                        patch.object(rc.subprocess, "run") as check:
                    if expected == actual:
                        rc.verify_headers(".", "x", expected)
                        check.assert_called_once()
                    else:
                        with self.assertRaises(ValueError):
                            rc.verify_headers(".", "x", expected)

    def test_junit_inventory(self):
        row = '<testcase name="a" status="run"/>'
        for bad in ("", row, '<testcase name="b" status="notrun"/>',
                    '<testcase name="b" status="run"><skipped/></testcase>',
                    '<testcase name="b" status="run"><failure/></testcase>'):
            self.path.write_text("<testsuite>" + row + bad + "</testsuite>")
            with self.assertRaises(ValueError):
                rc.check_tests(self.path, 2)
        self.path.write_text("<testsuite>" + row + row.replace('"a"', '"b"') + "</testsuite>")
        rc.check_tests(self.path, 2)

    def test_metric_identity_and_order(self):
        labels = ["traditional.set_get", "modern.set_get", "traditional.create",
                  "modern.create", "idl.parse_build", "tx.xcdr2", "rx.xcdr2", "tx.xcdr1", "rx.xcdr1"]
        rows = [f"{i},{('before','after')[i % 2]},{key}.{n}" for i in range(20)
                for key in labels for n in (1, 8, 128)]
        def write(data):
            self.path.write_text("round,first,metric\n" + "\n".join(data))
        write(rows)
        rc.check_pairs(self.path)
        for bad in (rows[1:], rows[1:] + rows[1:2], [rows[0].replace("before", "after")] + rows[1:]):
            write(bad)
            with self.assertRaises(ValueError):
                rc.check_pairs(self.path)


if __name__ == "__main__":
    unittest.main()
