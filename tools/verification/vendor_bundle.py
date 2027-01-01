# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Export verified UMAA build outputs, independent of Actions cache retention."""
from io import BytesIO
import json
import os
from pathlib import Path
import tarfile

from driver_cache import INDEX, check_path, files
from vendor_cache import digest, inventory, manifest, verify


JAR = Path("_fastgen/share/fastddsgen/java/fastddsgen.jar")
IDL = Path("benchmarks/vendors/Telemetry.idl")


def entries(system, sdk):
    windows = system == "Windows"
    suffix = ".exe" if windows else ""
    external = [Path("build-static/benchmarks/vendors") / f"static_{name}{suffix}"
                for name in ("FAST", "CYCLONE")]
    for component, paths in (("sdk", [sdk]), ("generator", [JAR]), ("static", external)):
        name = f"{system.lower()}-{component}"
        index = manifest(name)
        if not verify(name, json.loads(index.read_bytes())["key"], paths):
            raise ValueError(f"changed build output: {component}")
        yield index, "manifests/" + index.name
    if INDEX.is_file():
        yield INDEX, "manifests/drivers.json"
    for path in sorted(files(Path("."), windows) | set(external) | {JAR, IDL, Path("revisions.txt")}):
        yield path, path.as_posix()
    original = IDL.parent / "original"
    if original.is_dir():
        for path in sorted(original.rglob("*")):
            if path.is_file() and (path.suffix == ".idl" or path in (original/"LICENSE",original/"roots.tsv")):
                yield path, path.as_posix()
    # Limit each checkout to its distribution notices, never the source tree.
    for folder in ("_fastcdr", "_fastdds", "_cyclone", "_fastgen"):
        source = Path(folder)
        if not (source / ".git").exists():
            source = Path(os.environ["RUNNER_TEMP"]) / "verified-vendor" / "licenses" / folder
        for path in sorted(source.glob("*")):
            if path.name.upper().startswith(("LICENSE", "LICENCE", "NOTICE", "COPYING")) and path.is_file():
                yield path, f"licenses/{folder}/{path.name}"
    if windows:
        vcpkg = Path(os.environ["VCPKG_INSTALLATION_ROOT"]) / "installed/x64-windows"
        for path in sorted((vcpkg / "bin").glob("*.dll")):
            yield path, "vcpkg/bin/" + path.name
        for path in sorted((vcpkg / "share").glob("*/copyright")):
            yield path, "licenses/vcpkg/" + path.parent.name + "/copyright"


def add_text(archive, name, text):
    data = text.encode("utf-8")
    info = tarfile.TarInfo(name)
    info.size = len(data)
    archive.addfile(info, BytesIO(data))


def bundle():
    system = os.environ["RUNNER_OS"]
    sdk = Path(os.environ["CMAKE_PREFIX_PATH"])
    if (system not in ("Linux", "Windows")
            or sdk != Path(os.environ["RUNNER_TEMP"]) / "vendor-install"):
        raise ValueError("unexpected vendor build location or system")
    check_path(sdk)
    payload = dict((name, path) for path, name in entries(system, sdk))
    for path in payload.values():
        check_path(path)
        if not path.is_file():
            raise ValueError(f"missing build input: {path}")
    # Only the isolated, inventoried CMake install is a recursive input.
    installed = inventory(sdk)
    for name in installed:
        parts = Path(name).parts
        if (any(p.startswith(".") for p in parts)
                or name.lower().endswith((".key", ".pem", ".pfx", ".p12"))):
            raise ValueError(f"unexpected private SDK entry: {name}")
        payload["vendor-install/" + name] = sdk / name
    output = Path(f"vendor-build-{system}.tar.gz")
    partial = output.with_suffix(".tmp")
    checksums, links = [], {}
    with tarfile.open(partial, "w:gz", compresslevel=3) as archive:
        for name, path in sorted(payload.items()):
            info = archive.gettarinfo(str(path), arcname=name)
            if info.issym():
                # Rewrite any absolute install-time SONAME link for relocation.
                target = path.resolve(strict=True)
                target.relative_to(sdk.resolve())
                info.linkname = Path(os.path.relpath(target, path.parent)).as_posix()
                links[name] = info.linkname
                archive.addfile(info)
            else:
                checksums.append(f"{digest(path)}  {name}\n")
                with path.open("rb") as source:
                    archive.addfile(info, source if info.isfile() else None)
        add_text(archive, "SYMLINKS.json", json.dumps(links, sort_keys=True) + "\n")
        add_text(archive, "SHA256SUMS", "".join(checksums))
    partial.replace(output)
    checksum = f"{digest(output)}  {output.name}\n"
    Path(str(output) + ".sha256").write_bytes(checksum.encode("ascii"))
    print(checksum, end="")


if __name__ == "__main__":
    bundle()
