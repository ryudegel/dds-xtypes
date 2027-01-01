# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Record and verify exact, build-only GitHub Actions cache entries."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def inventory(root):
    """Hash the entire SDK, including SONAME links, or one named artifact."""
    root = Path(root)
    if root.is_symlink():
        raise ValueError(f"unexpected link at {root}")
    base = root.resolve(strict=True)
    result = {}

    def visit(path):
        mode = path.lstat().st_mode
        name = path.relative_to(root).as_posix()
        if stat.S_ISLNK(mode):
            target = path.resolve(strict=True)
            if not target.is_relative_to(base):
                raise ValueError(f"link outside vendor installation: {path}")
            result[name] = ["link", os.readlink(path)]
        elif stat.S_ISDIR(mode):
            for child in sorted(path.iterdir()):
                visit(child)
        elif stat.S_ISREG(mode):
            if path == root and not path.stat().st_size:
                raise ValueError(f"empty vendor artifact: {path}")
            result[name] = ["file", mode & 0o111, digest(path)]
        else:
            raise ValueError(f"unexpected vendor artifact: {path}")

    visit(root)
    if not result:
        raise ValueError(f"empty vendor installation: {root}")
    return result


def manifest(name):
    if not re.fullmatch(r"[a-z0-9-]+", name):
        raise ValueError("invalid cache name")
    return Path(".vendor-cache") / (name + ".json")


def describe(key, paths):
    if not key or not paths:
        raise ValueError("missing vendor cache key or paths")
    return {"key": key, "files": {Path(p).as_posix(): inventory(p) for p in paths}}


def record(name, key, paths):
    content = describe(key, paths)
    target = manifest(name)
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(json.dumps(content, sort_keys=True, separators=(",", ":")).encode())


def verify(name, key, paths):
    try:
        saved = json.loads(manifest(name).read_bytes())
        if saved["key"] != key or saved != describe(key, paths):
            raise ValueError("cache key or file inventory changed")
    except (ValueError, KeyError, TypeError, OSError, RuntimeError) as exc:
        print(f"{name}: cannot reuse cache ({exc})", file=sys.stderr)
        return False
    return True


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("record", "verify"))
    parser.add_argument("name")
    parser.add_argument("key")
    parser.add_argument("paths", nargs="+")
    args = parser.parse_args()
    if args.action == "record":
        record(args.name, args.key, args.paths)
    elif not verify(args.name, args.key, args.paths):
        sys.exit(1)
