# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Verify a trusted vendor-build artifact in isolation before using any runtime files."""
from contextlib import contextmanager
import json
import os
from pathlib import Path, PureWindowsPath
import posixpath
import re
import shutil
import tarfile
from tempfile import TemporaryDirectory
import zipfile

from driver_cache import check_path
from vendor_cache import digest

INDICES = {"SHA256SUMS", "SYMLINKS.json"}
MAX_INDEX_BYTES = 32 * 1024**2


def valid_name(name):
    # Only canonical, relative archive paths. Never let a Windows drive,
    # alternate stream, device or trailing-dot alias change a destination.
    if (not isinstance(name, str) or re.search(r"[\\:\x00-\x1f]", name)
            or any(not part or part.endswith((" ", ".")) or PureWindowsPath(part).is_reserved()
                   for part in name.split("/"))):
        raise ValueError(f"unsafe vendor bundle path: {name!r}")
    return name


def copy_file(source, target, mode):
    target.parent.mkdir(parents=True, exist_ok=True)
    with target.open("xb") as out:
        shutil.copyfileobj(source, out, 1024 * 1024)
    target.chmod(0o700 if mode & 0o111 else 0o600)


def unpack_tar(path, root, system):
    # Manually copy regular data only. tarfile's link resolution must never
    # cause a write through a link, even when the archive is malformed.
    files, links = set(), {}
    remaining = 4 * 1024**3
    with tarfile.open(path, "r|gz") as archive:
        for entry in archive:
            name = valid_name(entry.name)
            remaining -= entry.size
            if (name in files or name in links or entry.size < 0 or remaining < 0
                    or (name in INDICES and (not entry.isfile() or entry.size > MAX_INDEX_BYTES))
                    or len(files) + len(links) >= 100000):
                raise ValueError(f"duplicate or oversized vendor entry: {name}")
            if entry.issym():
                links[name] = entry.linkname
                continue
            if entry.isfile():
                stream = archive.extractfile(entry)
            elif entry.islnk() and entry.linkname in files:
                # Copy an already staged file. Both hashes are checked below.
                source = root / entry.linkname
                remaining -= source.stat().st_size
                if remaining < 0:
                    raise ValueError("oversized vendor bundle")
                stream = source.open("rb")
            else:
                raise ValueError(f"unexpected vendor entry: {name}")
            with stream:
                copy_file(stream, root / name, entry.mode)
            files.add(name)
    verify(root, files, links, system)


def inventory(root):
    checksums = {}
    for line in (root / "SHA256SUMS").read_text(encoding="utf-8").splitlines():
        expected, _, name = line.partition("  ")
        if name in checksums or not re.fullmatch("[0-9a-f]{64}", expected):
            raise ValueError("invalid or duplicate checksum")
        checksums[valid_name(name)] = expected
    links = json.loads((root / "SYMLINKS.json").read_bytes())
    if not isinstance(links, dict) or links.keys() & checksums.keys():
        raise ValueError("invalid vendor link inventory")
    return checksums, links


def verify(root, files, links, system):
    checksums, declared = inventory(root)
    required = {"benchmarks/vendors/Telemetry.idl", "revisions.txt",
                f"manifests/{system.lower()}-sdk.json", f"manifests/{system.lower()}-static.json"}
    if system == "Linux":
        required.add("build/alloc.so")
    if (not required <= checksums.keys() or files != set(checksums) | INDICES
            or links != declared or (system == "Windows" and links)):
        raise ValueError(f"incomplete or incompatible {system} vendor bundle")
    for name, expected in checksums.items():
        if digest(root / name) != expected:
            raise ValueError(f"vendor file checksum mismatch: {name}")
    # The exporter flattens SONAME chains to a relative, canonical path
    # to a regular SDK file. Materialize only that exact relationship.
    for name, link in links.items():
        parent = posixpath.dirname(valid_name(name))
        target = posixpath.normpath(posixpath.join(parent, link))
        if (not name.startswith("vendor-install/") or not target.startswith("vendor-install/")
                or target not in checksums or link != posixpath.relpath(target, parent)):
            raise ValueError(f"invalid vendor SDK link: {name}")
        (root / name).parent.mkdir(parents=True, exist_ok=True)
        (root / name).symlink_to(link)


def copy_directory(path, root, system):
    # Never run from a directory containing unrelated libraries. Copy only
    # the files on the integrity list into the same layout as archive mode.
    for name in INDICES:
        check_path(path / name)
        if not (path / name).is_file() or (path / name).stat().st_size > MAX_INDEX_BYTES:
            raise ValueError(f"invalid vendor inventory: {name}")
        shutil.copyfile(path / name, root / name)
    checksums, links = inventory(root)
    for name in checksums:
        source = path / name
        check_path(source)
        if not source.is_file():
            raise ValueError(f"invalid vendor file: {name}")
        with source.open("rb") as stream:
            copy_file(stream, root / name, source.stat().st_mode)
    for name, target in links.items():
        source = path / valid_name(name)
        check_path(source.parent)
        if not source.is_symlink() or os.readlink(source) != target:
            raise ValueError(f"unexpected vendor SDK link: {name}")
    verify(root, set(checksums) | INDICES, links, system)


@contextmanager
def open_bundle(path, system):
    """Yield an absolute build root for a trusted Actions ZIP, tar.gz or directory."""
    if system not in ("Windows", "Linux"):
        raise ValueError(f"unsupported benchmark system: {system}")
    name = f"vendor-build-{system}.tar.gz"
    path = Path(path).absolute()
    with TemporaryDirectory(prefix="dds-bench-") as temp:
        root = Path(temp).absolute() / "runtime"
        root.mkdir()
        if path.is_dir() and (path / "SHA256SUMS").is_file():
            copy_directory(path, root, system)
        else:
            if path.is_dir():
                path = path / name
            if path.suffix.lower() == ".zip":
                with zipfile.ZipFile(path) as archive:
                    path = root.parent / name
                    for item, limit in ((name, 2 * 1024**3), (name + ".sha256", 512)):
                        if archive.namelist().count(item) != 1 or archive.getinfo(item).file_size > limit:
                            raise ValueError(f"missing, duplicate or oversized {item}")
                        with archive.open(item) as source:
                            copy_file(source, root.parent / item, 0o600)
            if path.name != name:
                raise ValueError(f"expected {name}")
            checksum = path.with_name(name + ".sha256")
            if (not path.is_file() or not checksum.is_file() or checksum.stat().st_size > 512
                    or checksum.read_text(encoding="ascii").strip() != f"{digest(path)}  {name}"):
                raise ValueError(f"vendor archive checksum mismatch: {name}")
            unpack_tar(path, root, system)
        yield root
