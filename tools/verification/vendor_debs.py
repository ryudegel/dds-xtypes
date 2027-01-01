# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Restore the two #92 Ubuntu runtime packages, checked against signed apt indexes."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import zipfile

NAME = "vendor-92-noble-amd64-v1"
REPO = "repos/ryudegel/dds-xtypes/actions/artifacts"
PACKAGES = {"libfoonathan-memory0.7.3t64": "0.7.3-2.1build1",
            "libtinyxml2-10": "10.0.0+dfsg-2"}


def index():
    expected = {}
    for package, version in PACKAGES.items():
        data = subprocess.check_output(["apt-cache", "show", f"{package}:amd64={version}"],
                                       text=True)
        hashes = set(re.findall(r"^SHA256: ([0-9a-f]{64})$", data, re.M))
        if len(hashes) != 1:
            raise ValueError(f"missing or conflicting apt checksum for {package}")
        expected[f"{package}_{version}_amd64.deb"] = hashes.pop()
    return expected


def restore(root, expected):
    items = json.loads(subprocess.check_output(
        ["gh", "api", f"{REPO}?name={NAME}&per_page=10"]))["artifacts"]
    for item in items:
        if item["expired"] or item["name"] != NAME or item["size_in_bytes"] > 2000000:
            continue
        archive = root.parent / "runtime-debs.zip"
        with archive.open("wb") as output:
            subprocess.run(["gh", "api", f"{REPO}/{int(item['id'])}/zip"], stdout=output, check=True)
        with zipfile.ZipFile(archive) as z:
            if sorted(z.namelist()) != sorted(expected) or any(
                    f.file_size > 2000000 for f in z.infolist()):
                continue
            packages = {k: z.read(k) for k in expected}
        if all(hashlib.sha256(data).hexdigest() == expected[k] for k, data in packages.items()):
            for k, data in packages.items():
                (root / k).write_bytes(data)
            print("Reused verified GitHub artifact", item["id"])
            return True
        print("Rejected artifact with wrong apt digest", item["id"])
    return False


def main():
    root = Path("runtime-debs")
    root.mkdir()
    try:
        expected = index()
    except (ValueError, subprocess.CalledProcessError):
        subprocess.run(["sudo", "apt-get", "update"], check=True)
        expected = index()
    try:
        hit = restore(root, expected)
    except (subprocess.CalledProcessError, zipfile.BadZipFile, ValueError, KeyError):
        print("GitHub runtime archive unavailable, fetching from Ubuntu")
        hit = False
    if not hit:
        subprocess.run(["apt-get", "download", *[f"{k}:amd64={v}" for k, v in PACKAGES.items()]],
                       cwd=root, check=True)
    for name, digest in expected.items():
        file = root / name
        if hashlib.sha256(file.read_bytes()).hexdigest() != digest:
            raise ValueError(f"invalid package: {name}")
        print(digest, name)
        subprocess.run(["dpkg-deb", "-x", file, "runtime-libs"], check=True)
    with open(os.environ["GITHUB_OUTPUT"], "a") as out:
        print("save=" + str(not hit).lower(), file=out)


if __name__ == "__main__":
    main()
