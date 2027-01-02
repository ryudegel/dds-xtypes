# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Validate the pinned RC inputs and the evidence required from B56."""
from collections import Counter
import csv
import os
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

REF = "refs/heads/release/xtypes-v2.4.0-rc.1"
CORE = "cc73df350accb257f7ae67bb81c49b812f474cde"
B53 = "36062b996618e63a1eb5a60b2159f6fd52d6ca34"
PREVIOUS = "a06be81dd74736f871f6aa3dc7fe72d52b4b8a36"
MANIFEST = "b7cb2e9538a516b89aee2b24c3c6d7180535dd98"
# 두 시점의 고지문이 다르다. 주석을 건너뛰지 않고 검토한 트리 전체를 각각 고정한다.
HEADERS = "4e0119cae53991f2e236e0b3631f46d2197076c4"
B53_HEADERS = "b7a2eabff45f17bf1b28182d9d0bc5d724dd9f49"


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def check_request(env):
    sha = env["SOURCE_SHA"]
    require(env["GITHUB_REF"] == REF and env["GITHUB_EVENT_NAME"] == "workflow_dispatch",
            "unexpected candidate ref or event")
    require(re.fullmatch("[a-f0-9]{40}", sha) and sha == env["GITHUB_SHA"],
            "source_sha must be the exact 40-character RC commit")
    require(env["REQUESTED"] in ("full", "both-vendors"), "select full or both-vendors")
    require(env["BENCH_PRESET"] == "release" and not env["BENCH_TRIALS"] and not env["BENCH_ARGS"],
            "the candidate requires the unchanged release profile")


def verify_headers(root, expected, headers):
    def revision(name):
        return subprocess.check_output(["git", "-C", root, "rev-parse", name], text=True).strip()

    require(revision("HEAD") == expected, f"unexpected revision in {root}")
    require(revision("HEAD:product/public-headers.txt") == MANIFEST, "SDK manifest drift")
    require(revision("HEAD:product/include") == headers, "SDK header tree drift")
    subprocess.run(["git", "-C", root, "diff", "--exit-code", "HEAD", "--",
                    "product/include", "product/public-headers.txt"], check=True)


def check_dispatch():
    check_request(os.environ)
    verify_headers(".", os.environ["GITHUB_SHA"], HEADERS)
    pins = {"r24": 4, "r23-verification": 5, "release-memory": 1, "vendor-job": 1,
            "windows-vendor": 1, "live-job": 1, "umaa": 1, "quick": 1}
    for name, count in pins.items():
        workflow = Path(".github/workflows", "xtypes-" + name + ".yml").read_text(encoding="utf-8")
        require(workflow.count(CORE) == count, f"check DDS CDR pins in {name}")
    stage = "B56" if os.environ["REQUESTED"] == "full" else "B57"
    with Path(os.environ["GITHUB_STEP_SUMMARY"]).open("a", encoding="utf-8") as out:
        print(f"### DDS XTypes v2.4.0-rc.1 · {stage}\n\n"
              f"Candidate `{os.environ['GITHUB_SHA']}`  \nDDS CDR `{CORE}`  \n"
              f"SDK header tree `{HEADERS}`", file=out)


def verify_pair():
    verify_headers(".", os.environ["GITHUB_SHA"], HEADERS)
    verify_headers("_prior", B53, B53_HEADERS)
    require(subprocess.check_output(["git", "-C", "_previous", "rev-parse", "HEAD"],
                                    text=True).strip() == PREVIOUS, "wrong prior consumer revision")
    with Path("revisions.txt").open("a", encoding="utf-8") as log:
        print(f"Before {B53}\nPrevious consumers {PREVIOUS}\nHeaders {HEADERS}\n"
              f"B53 headers {B53_HEADERS}\nManifest {MANIFEST}", file=log)


def check_tests(path, count):
    cases = ET.parse(path).findall(".//testcase")
    names = {case.get("name") for case in cases}
    require(len(cases) == len(names) == count and all(names), f"unexpected test inventory in {path}")
    for case in cases:
        require(case.get("status") == "run" and not any(case.find(tag) is not None
                for tag in ("failure", "skipped", "error")), f"incomplete test in {path}: {case.get('name')}")
    print(path, len(cases), "PASS")


def check_pairs(path):
    # 두 실행 파일이 같은 지표를 함께 누락해도 검출한다.
    metrics = ("traditional.set_get", "modern.set_get", "traditional.create", "modern.create",
               "idl.parse_build", "tx.xcdr1", "tx.xcdr2", "rx.xcdr1", "rx.xcdr2")
    expected = Counter((str(i), "after" if i % 2 else "before", f"{name}.{width}")
                       for i in range(20) for name in metrics for width in (1, 8, 128))
    with Path(path).open(encoding="utf-8", newline="") as stream:
        actual = Counter((r["round"], r["first"], r["metric"]) for r in csv.DictReader(stream))
    require(actual == expected, "incomplete or duplicate B53 revision pairs")
    print("B53 vs candidate: 27 metrics, 20 alternating pairs each")


if __name__ == "__main__":
    mode = sys.argv[1]
    if mode == "dispatch":
        check_dispatch()
    elif mode == "pair":
        verify_pair()
    elif mode == "shared":
        check_tests("build/results.xml", 170)
        check_tests("consumer/sdk-tests.xml", 20)
        if sys.platform.startswith("linux"):
            check_tests("leak/leak.xml", 15)
        check_pairs("revision-pairs.csv")
    elif mode == "clang":
        check_tests("build/clang.xml", 170)
    else:
        raise SystemExit("use dispatch, pair, shared or clang")
