# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Linux precheck archives: verified outputs only, never CMake internals or results."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import zipfile

import ci_artifact as ci
import precheck_cache as cache

ERRORS = ci.ERRORS + (zipfile.BadZipFile,)
LEGACY = "1299dcad2936b8c848969847f4c132bf9536c0f81eedfe518e2309d2af380ac5"


def generation_key():
    rows = subprocess.check_output(["git", "ls-tree", "-rz", "HEAD"]).split(b"\0")
    selected = sorted(row for row in rows if row and not row.endswith((b".md", b"CMakeLists.txt"))
                      and row.split(b"\t", 1)[1].startswith((b"tools/codegen/", b"tests/idlgen/",
                                                            b"benchmarks/vendors/Telemetry.idl")))
    inputs = hashlib.sha256(b"\0".join(selected)).hexdigest()
    recipe = hashlib.sha256()
    for file in ("tools/codegen/CMakeLists.txt", "adapters/dds_cdr/CMakeLists.txt"):
        recipe.update(Path(file).read_bytes())
    return inputs + "-" + recipe.hexdigest()


def unpack(path, folder, names):
    with zipfile.ZipFile(path) as archive:
        total = 0
        for name, exe in names.items():
            if archive.namelist().count(name) != 1:
                raise ValueError(f"missing or duplicate {name}")
            total += archive.getinfo(name).file_size
            if total > 1024 ** 3:
                raise ValueError("oversized precheck archive")
            out = folder / name
            out.parent.mkdir(parents=True, exist_ok=True)
            with archive.open(name) as src, out.open("xb") as dest:
                shutil.copyfileobj(src, dest)
            if not out.stat().st_size:
                raise ValueError(f"empty {name}")
            out.chmod(0o755 if exe else 0o644)


def extract(path, job, key):
    programs, data = cache.outputs(job)
    names = {p.as_posix(): p in programs for p in programs | data}
    with TemporaryDirectory() as temp:
        root = Path(temp)
        unpack(path, root, dict(names, **{"index.json": False}))
        if cache.inventory(root, job, key) != json.loads((root / "index.json").read_bytes()):
            raise ValueError("precheck manifest mismatch")
        cache.transfer(root, cache.CACHE, job)
        shutil.copyfile(root / "index.json", cache.CACHE / "index.json")


def headers(path):
    data = cache.outputs("idlgen")[1]
    required = [p for p in data if p.parts[0] in ("tools", "adapters")]
    with TemporaryDirectory() as temp:
        root = Path(temp)
        unpack(path, root, {"build/" + p.as_posix(): False for p in required})
        for rel in required:
            out = cache.BUILD / rel
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(root / "build" / rel, out)
    shutil.copytree(cache.BUILD / cache.ADAPTER / "generated_static",
                    cache.BUILD / "fixture", dirs_exist_ok=True)
    return len(required)


def restore(job, key):
    for number, path in ci.candidates(key):
        try:
            extract(path, job, key)
            ci.output("hit", "true")
            ci.note(f"{job} #{number} verified artifact: {len(cache.outputs(job)[0])} programs")
            return
        except ERRORS as exc:
            print("Rejected precheck:", exc)
    if job == "idlgen":
        generation = generation_key()
        for number, path in ci.candidates("idl-outputs-" + generation):
            try:
                count = headers(path)
                ci.output("headers", "true")
                ci.note(f"#{number} verified {count} generated files")
                return
            except ERRORS as exc:
                print("Rejected generator artifact:", exc)
        if generation == LEGACY + "-d0701696999519ea7b4c9815c534276b8bf148388719a08bba9c38875b79a471":
            try:
                count = headers(ci.download(*ci.PINNED["generated-idl-headers"]))
                ci.output("headers", "true")
                ci.note(f"#96 verified {count} generated files and reused 7 fixture copies")
            except ERRORS as exc:
                print("Unavailable #96 headers:", exc)


def main(action, job):
    key = os.environ["CACHE_KEY"]
    if action == "restore":
        if job == "idlgen":
            ci.output("generation", generation_key())
        restore(job, key)
    elif action == "validate":
        if cache.key(job) != key:
            raise ValueError("verification runner does not match the build environment")
        extract(ci.current(), job, key)
        if not cache.restore(job, key):
            raise ValueError("uploaded precheck could not be restored")
        ci.note(f"{job} round trip verified: installed {len(cache.outputs(job)[0])} programs from uploaded ZIP")
    else:
        raise ValueError(action)


if __name__ == "__main__":
    main(*sys.argv[1:])
