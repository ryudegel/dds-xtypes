# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Keep vcpkg binary archives separate from the installed tree and the benchmark ZIP."""
import json
import os
from pathlib import Path
import re
import shutil
import sys
import zipfile

import ci_artifact as ci
from vendor_cache import manifest, verify

PACKAGES = Path(os.environ["RUNNER_TEMP"]) / "vendor-packages"
INDEX = manifest("windows-deps")
KEY = os.environ["WIN_DEPS_KEY"]


def restore(path):
    with zipfile.ZipFile(path) as archive:
        if archive.getinfo("index.json").file_size > 1024 ** 2:
            raise ValueError("oversized vcpkg inventory")
        raw = archive.read("index.json")
        data = json.loads(raw)
        if data["key"] != KEY:
            raise ValueError("vcpkg ABI mismatch")
        files = data["files"][PACKAGES.as_posix()]
        if set(archive.namelist()) != set(files) | {"index.json"}:
            raise ValueError("unexpected vcpkg file list")
        limit = 1024 ** 3
        for name in files:
            if not re.fullmatch(r"[0-9a-f]{2}/[0-9a-f]{40,64}\.zip", name):
                raise ValueError("unexpected vcpkg package name")
            limit -= archive.getinfo(name).file_size
            if limit < 0:
                raise ValueError("oversized vcpkg package archive")
            target = PACKAGES / name
            target.parent.mkdir(parents=True, exist_ok=True)
            with archive.open(name) as src, target.open("xb") as dst:
                shutil.copyfileobj(src, dst)
        INDEX.parent.mkdir(exist_ok=True)
        INDEX.write_bytes(raw)
    if not verify("windows-deps", KEY, [PACKAGES]):
        raise ValueError("invalid vcpkg archives")


if sys.argv[1] == "restore":
    for number, archive in ci.candidates(KEY):
        try:
            restore(archive)
            ci.output("hit", "true")
            ci.note(f"Windows #{number} vcpkg packages verified; vcpkg will recheck individual ABIs")
            break
        except ci.ERRORS + (zipfile.BadZipFile,) as exc:
            print("Skipping vcpkg artifact:", exc)
            shutil.rmtree(PACKAGES, ignore_errors=True)
            INDEX.unlink(missing_ok=True)
elif sys.argv[1] == "stage":
    if not verify("windows-deps", KEY, [PACKAGES]):
        raise ValueError("cannot publish invalid vcpkg packages")
    shutil.copytree(PACKAGES, "vcpkg-archives")
    shutil.copyfile(INDEX, "vcpkg-archives/index.json")
