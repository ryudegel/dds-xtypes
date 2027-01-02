# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Promote both verified B59 archives without rebuilding any native code."""
import argparse
import hashlib
import io
from pathlib import Path
import zipfile

HERE = Path(__file__).resolve().parent
MANUALS = HERE.parents[1] / "docs/manual"
VERSION = "v2.4.0"
RC = VERSION + "-rc.1"


def digest(data):
    return hashlib.sha256(data).hexdigest()


def checksums(files):
    return "".join(f"{digest(files[name])}  {name}\n" for name in sorted(files)).encode("ascii")


def promote(path, expected):
    content = path.read_bytes()
    if digest(content) != expected:
        raise ValueError(f"B59 ZIP mismatch: {path.name}")
    before = path.stem + "/"
    after = before.replace(RC, VERSION)
    with zipfile.ZipFile(io.BytesIO(content)) as source:
        files = {i.filename.removeprefix(before): source.read(i) for i in source.infolist()}
        manifest = files.pop("SHA256SUMS")
        if manifest != checksums(files):
            raise ValueError("B59 manifest mismatch")
        original = files.copy()
        for name in ("API.ko.html", "XTypes-Developer-R2.4.ko.html", "XTypes-User-R2.4.ko.html"):
            files["docs/" + name] = (MANUALS / name).read_bytes()
        files["RELEASE-NOTES.ko.md"] = (HERE / "RELEASE-NOTES.ko.md").read_bytes()
        files["index.html"] = (files["index.html"].decode("utf-8")
                               .replace(RC, VERSION).replace("릴리스 후보", "정식 버전").encode("utf-8"))
        files["SHA256SUMS"] = checksums(files)
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w") as output:
            for i in source.infolist():
                name = i.filename.removeprefix(before)
                info = zipfile.ZipInfo(after + name, i.date_time)
                info.create_system = i.create_system
                info.external_attr = i.external_attr
                output.writestr(info, files[name], zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(buf) as checked:
        for name, data in files.items():
            if checked.read(after + name) != data:
                raise ValueError(f"Bad archive entry: {name}")
            if name not in {"index.html", "SHA256SUMS", "RELEASE-NOTES.ko.md"} and not name.startswith("docs/"):
                if data != original[name]:
                    raise ValueError(f"Unexpected change: {name}")
    return path.name.replace(RC, VERSION), buf.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rc-dir", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    sources = (HERE.parent / "b59/SHA256SUMS.txt").read_text(encoding="ascii")
    results = {}
    for line in sources.splitlines():
        expected, name = line.split()
        filename, data = promote(args.rc_dir / name, expected)
        results[filename] = data
    if set(results) != {f"DDS-XTypes-{VERSION}-{os}-x64.zip" for os in ("windows", "linux")}:
        raise ValueError("Expected both platform archives")
    results["SHA256SUMS.txt"] = checksums(results)
    args.out.mkdir(parents=True, exist_ok=True)
    for name, data in results.items():
        (args.out / name).write_bytes(data)
        print(digest(data), name)


if __name__ == "__main__":
    main()
