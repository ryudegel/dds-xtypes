# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Read only integrity-checked artifacts from this repository's main verification runs."""
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

from vendor_cache import digest

REPO = "ryudegel/dds-xtypes"
API = "repos/" + REPO + "/actions/"
WORKFLOW = "xtypes-r23-verification.yml"
PINNED = {
    "vendor-build-Linux": (92, 18301014192, "6c8003f42b5c9ea2d1a171390782972d695c42a0256ce195adfb299acba6a82f"),
    "vendor-build-Windows": (92, 18303567388, "8abd0be964d15f4777d20a12c39216110505e2d8eb5ad5a72b42478163a3ba3e"),
    "generated-idl-headers": (96, 18310099455, "e3153d706bd73364ed39ef36957ef47d919717747c6ef8a5ca87c24ad2cc78fb"),
}
ERRORS = (OSError, ValueError, KeyError, TypeError, RuntimeError, subprocess.SubprocessError)


def note(message):
    print(message, flush=True)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as out:
            print("- " + message, file=out)


def output(name, value):
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as out:
        print(f"{name}={value}", file=out)


def query(path):
    return json.loads(subprocess.check_output(["gh", "api", API + path], timeout=45))


def download(number, artifact, checksum):
    if not re.fullmatch("[0-9a-f]{64}", checksum) or not isinstance(artifact, int):
        raise ValueError("missing GitHub artifact digest or id")
    folder = Path(tempfile.mkdtemp(dir=os.environ["RUNNER_TEMP"]))
    path = folder / "verified.zip"
    with path.open("xb") as out:
        subprocess.run(["gh", "api", API + f"artifacts/{artifact}/zip"],
                       stdout=out, check=True, timeout=180)
    if digest(path) != checksum:
        raise ValueError("GitHub ZIP digest mismatch")
    note(f"Verified ZIP #{number} · artifact {artifact} · SHA256 {checksum}")
    return path


def latest(name):
    # Never consume a pull request, a fork or this run's unverified output.
    items = query("artifacts?per_page=50&name=" + name)["artifacts"]
    for item in items:
        src = item.get("workflow_run") or {}
        if (item["name"] != name or item["expired"] or src.get("head_branch") != "main"
                or src.get("head_repository_id") != int(os.environ["GITHUB_REPOSITORY_ID"])
                or src["id"] >= int(os.environ["GITHUB_RUN_ID"])):
            continue
        run = query(f"runs/{src['id']}")
        if (run["path"] == ".github/workflows/" + WORKFLOW
                and run["event"] in ("workflow_dispatch", "workflow_run")
                and run["head_sha"] == src["head_sha"] and run["head_branch"] == "main"
                and run["head_repository"]["full_name"] == REPO):
            return run["run_number"], item["id"], item["digest"].removeprefix("sha256:")
    return None


def candidates(name):
    previous = None
    try:
        previous = latest(name)
        if previous:
            yield previous[0], download(*previous)
    except ERRORS as exc:
        print("No usable recent artifact:", exc)
    pinned = PINNED.get(name)
    if pinned and pinned != previous:
        try:
            yield pinned[0], download(*pinned)
        except ERRORS as exc:
            print("Pinned artifact unavailable:", exc)


def current():
    return download(int(os.environ["GITHUB_RUN_NUMBER"]), int(os.environ["ARCHIVE_ID"]),
                    os.environ["ARCHIVE_DIGEST"].removeprefix("sha256:"))
