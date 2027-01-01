# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Hydrate exact vendor components from verified workflow artifacts before Actions cache."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import zipfile

import ci_artifact as ci
import driver_cache as drivers
from vendor_bundle import JAR
from vendor_cache import digest, inventory, manifest, record, verify
from vendor_runtime import open_bundle

SYSTEM = os.environ.get("RUNNER_OS", "Linux")
WINDOWS = SYSTEM == "Windows"
PREFIX = SYSTEM.lower()
SDK = Path(os.environ.get("CMAKE_PREFIX_PATH", "vendor-install"))
EXTERNAL = [Path("build-static/benchmarks/vendors") / ("static_" + name + (".exe" if WINDOWS else ""))
            for name in ("FAST", "CYCLONE")]
IDL = Path("benchmarks/vendors/Telemetry.idl")
STAGED = Path(os.environ.get("RUNNER_TEMP", ".")) / "verified-vendor"
ERRORS = ci.ERRORS + (tarfile.TarError, zipfile.BadZipFile)


def index(root, kind):
    name = "drivers" if kind == "drivers" else PREFIX + "-" + kind
    return json.loads((root / "manifests" / (name + ".json")).read_bytes())


def copy_one(source, dest, expected):
    # ZIP extraction reduces permissions. Reconstruct only the recorded execute bits.
    if expected[0] != "file" or expected[1] not in (0, 1, 8, 9, 64, 65, 72, 73):
        raise ValueError("unexpected vendor mode")
    if source.is_symlink() or digest(source) != expected[2]:
        raise ValueError("unexpected vendor file")
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, dest)
    dest.chmod(0o600 | expected[1])


def sdk_files(root, dest, entries):
    # Bundle export flattens SONAME chains. Restore the original relative links
    # only when they resolve to the same already verified target.
    source = root / "vendor-install"
    if inventory(source).keys() != entries.keys():
        raise ValueError("SDK file set changed")
    for name, expected in entries.items():
        if expected[0] == "link":
            link = Path(expected[1])
            if (not (source / name).is_symlink() or link.is_absolute() or len(link.parts) != 1
                    or (source / name).resolve(strict=True) != (source / name).parent.joinpath(link).resolve(strict=True)):
                raise ValueError("unexpected SDK symlink")
            (dest / name).parent.mkdir(parents=True, exist_ok=True)
            (dest / name).symlink_to(link)
        else:
            copy_one(source / name, dest / name, expected)


def install(root, kind, key, paths):
    name = PREFIX + "-" + kind
    saved = index(root, kind)
    if saved["key"] != key or set(saved["files"]) != {p.as_posix() for p in paths}:
        return False
    if any(p.exists() or p.is_symlink() for p in paths):
        return False
    try:
        for path in paths:
            entries = saved["files"][path.as_posix()]
            if kind == "sdk":
                sdk_files(root, path, entries)
            else:
                copy_one(root / path, path, entries["."])
        target = manifest(name)
        target.parent.mkdir(exist_ok=True)
        shutil.copyfile(root / "manifests" / target.name, target)
        if not verify(name, key, paths):
            raise ValueError("installed inventory mismatch")
    except ERRORS:
        for path in paths:
            if path.is_dir():
                shutil.rmtree(path)
            else:
                path.unlink(missing_ok=True)
        manifest(name).unlink(missing_ok=True)
        raise
    return True


def dependencies():
    keys = {"sdk": (os.environ["SDK_KEY"], [SDK]), "generator": (os.environ["GEN_KEY"], [JAR])}
    found = set()
    for number, path in ci.candidates("vendor-build-" + SYSTEM):
        try:
            with open_bundle(path, SYSTEM) as root:
                for kind, (key, paths) in keys.items():
                    if kind in found:
                        continue
                    if install(root, kind, key, paths):
                        found.add(kind)
                        ci.output(kind, "true")
                        ci.note(f"{SYSTEM} #{number} verified artifact hit: {kind}")
                if len(found) == 2:
                    if digest(IDL) == digest(root / IDL):
                        shutil.copytree(root, STAGED, symlinks=True)
                        ci.output("source", str(number))
                    return
        except ERRORS as exc:
            print("Vendor package rejected:", exc)
    ci.note(f"{SYSTEM} artifact misses: " + ", ".join(sorted(keys.keys() - found)))


def matching_dependencies(root):
    return all(digest(manifest(PREFIX + "-" + name)) ==
               digest(root / "manifests" / (PREFIX + "-" + name + ".json"))
               for name in ("sdk", "generator"))


def static():
    if not STAGED.exists() or not matching_dependencies(STAGED):
        return
    key = os.environ["STATIC_KEY"]
    old = index(STAGED, "static")["key"]
    if key != old:
        # #92's static key included SMART-only Core options. Permit migration
        # only for the audited external sources, recipes and identical dependencies.
        if os.environ["SOURCE_RUN"] != "92" or not compatible_external():
            return
    if install(STAGED, "static", old, EXTERNAL):
        if old != key:
            record(PREFIX + "-static", key, EXTERNAL)
        ci.output("static", "true")
        ci.note(SYSTEM + " verified artifact hit: static_FAST, static_CYCLONE")


def compatible_external():
    rows = subprocess.check_output(["git", "ls-tree", "-rz", "HEAD"]).split(b"\0")
    inputs = sorted(row for row in rows if row and not row.endswith(b".md") and
                    row.split(b"\t", 1)[1].startswith((b"benchmarks/", b"cmake/", b"CMakeLists.txt")))
    if hashlib.sha256(b"\0".join(inputs)).hexdigest() != "20ce46c0d04ca0f7075cfca3127238bbb35d6382610583837108996fa4de944c":
        return False
    if WINDOWS:
        recipe = Path("tools/verification/windows_vendor.py").read_text(encoding="utf-8")
        expected = "f342fd21533b2236641ca5e622d8ae103c1498d97c3018eeef52a4f0ebf164cf"
    else:
        text = Path(".github/workflows/xtypes-vendor-job.yml").read_text(encoding="utf-8")
        recipe = text.split("        id: build_static\n", 1)[-1].split("\n      - ", 1)[0]
        expected = "25b92ab31791126b12594d3387822bcc164787d171e1bd4cfcca14ef48e8d327"
    return hashlib.sha256(recipe.encode()).hexdigest() == expected


def stage_drivers():
    if not STAGED.exists() or not matching_dependencies(STAGED):
        return
    info = index(STAGED, "drivers")
    if info["key"] != os.environ["DRIVER_KEY"]:
        return
    entries = info["files"][drivers.PAYLOAD.as_posix()]
    for path in drivers.files(STAGED, WINDOWS):
        copy_one(STAGED / path, drivers.PAYLOAD / path, entries[path.as_posix()])
    shutil.copyfile(STAGED / "manifests/drivers.json", drivers.INDEX)
    ci.output("drivers", "true")
    ci.note(SYSTEM + " matched paired driver artifact, checking installed payload next")


def validate():
    with open_bundle(ci.current(), SYSTEM) as root:
        for path in drivers.files(Path("."), WINDOWS) | set(EXTERNAL + [JAR, IDL]):
            if digest(path) != digest(root / path):
                raise ValueError(f"uploaded file mismatch: {path}")
        if not matching_dependencies(root) or index(root, "drivers")["key"] != os.environ["DRIVER_KEY"]:
            raise ValueError("dependency or driver identity mismatch")
        ci.note(SYSTEM + " uploaded build round trip verified: 8 executables, SDK, generator and IDL")


if __name__ == "__main__":
    action = sys.argv[1]
    if action == "validate":
        validate()
    else:
        try:
            {"dependencies": dependencies, "static": static, "drivers": stage_drivers}[action]()
        except ERRORS as exc:
            print("Falling back to normal cache and build:", exc)
