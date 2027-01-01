# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Cache paired UMAA drivers independently of the runtime measurement plan."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from vendor_cache import describe, digest, manifest


CACHE = Path(".vendor-cache/drivers")
PAYLOAD = CACHE / "bin"
INDEX = CACHE / "index.json"


# DCR-919 originally keyed these programs by the entire checkout. Preserve
# that exact lookup only for its native inputs, including both build workflows.
FIRST_RUNTIME_SHA = "e2164a628e8859da940b355cb3cc5a57d475e7b9"
FIRST_RUNTIME_INPUTS = "506fd61fa110c6dd8119d1a0ddc3f377ebb0fd0de21956e62437343e09db07ed"
RUNTIME_ONLY = {
    # Standalone A09 imports do not build or link the vendor drivers.
    b".github/workflows/xtypes-umaa-perf.yml", b"tests/umaa/perf.cpp", b"tests/umaa/perf.py",
    # This request only schedules verification and never configures a build.
    b".github/workflows/xtypes-standard-request.yml",
    # Offline packaging consumes existing drivers and has no native build steps.
    b".github/workflows/xtypes-desktop.yml", b"tools/verification/desktop.py",
    b"tools/verification/desktop_pack.py",
    b".github/workflows/xtypes-quick.yml", b"tools/verification/quick_replay.py",
    b"tools/verification/test_quick_replay.py",
    b"DEVELOPMENT_BATCH_STATUS.tsv", b"design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv",
    *(b"tools/verification/" + name for name in (
        b"precheck_cache.py", b"test_precheck_cache.py", b"precheck_artifact.py",
        b"ci_artifact.py", b"test_ci_artifact.py", b"vendor_artifact.py", b"vendor_bundle.py",
        b"vcpkg_artifact.py",
        b"driver_cache.py", b"test_driver_cache.py", b"vendor_bench.py", b"vendor_plan.py",
        b"vendor_runtime.py", b"vendor_subset.py", b"windows_vendor_trials.py",
        b"test_vendor_plan.py", b"test_vendor_runtime.py", b"test_vendor_launcher.py",
        b"test_vendor_subset.py", b"vendor_debs.py", b"vendor_preflight.py",
        b"test_vendor_preflight.py")),
}


def native_inputs(entries):
    # R2.3 only schedules the reusable jobs. Keep the #96 caller entry as
    # a stable cache namespace so its existing binaries remain addressable.
    # The actual OS build workflows and their inputs remain content-keyed.
    caller = b".github/workflows/xtypes-r23-verification.yml"
    caller_namespace = b"100644 blob 20b321afd822db556aa6a95915ef7d5fcf57f1e2"
    # NUL-terminated, mode/type/blob id plus path. New unknown files invalidate
    # reuse. Keep generators, CMake, C++ headers, flags and workflows in scope.
    rows = []
    for entry in entries.split(b"\0"):
        if not entry:
            continue
        _, path = entry.split(b"\t", 1)
        if path == caller:
            rows.append(caller_namespace + b"\t" + caller)
        elif path not in RUNTIME_ONLY and not path.endswith(b".md"):
            rows.append(entry)
    if not rows:
        raise ValueError("empty native input inventory")
    return hashlib.sha256(b"\0".join(sorted(rows))).hexdigest()


def build_source(revision):
    if not (Path(".git").exists() and len(revision) == 40):
        return revision
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if head != revision:
        raise ValueError("checked out source changed during benchmark build")
    tree = subprocess.check_output(["git", "ls-tree", "--full-tree", "-r", "-z", head])
    signature = native_inputs(tree)
    return FIRST_RUNTIME_SHA if signature == FIRST_RUNTIME_INPUTS else "inputs-" + signature


def cache_key(bundle=None):
    # SDK and generator manifests bind toolchains, flags, versions and files.
    facts = {name: os.environ[name] for name in (
        "RUNNER_OS", "RUNNER_ARCH", "ImageVersion", "GITHUB_SHA", "BASELINE_SHA",
        "CORE_SHA", "BENCH_UMAA", "CMAKE_PREFIX_PATH")}
    system = facts["RUNNER_OS"].lower()
    if system not in ("windows", "linux") or facts["BENCH_UMAA"] != "ON" or not all(facts.values()):
        raise ValueError("expected complete UMAA benchmark build environment")
    facts["GITHUB_SHA"] = build_source(facts["GITHUB_SHA"])
    def component(kind):
        name = system + "-" + kind
        return manifest(name) if bundle is None else bundle / "manifests" / (name + ".json")

    source = Path(".") if bundle is None else bundle
    facts.update(workspace=str(Path.cwd()), idl=digest(source / "benchmarks/vendors/Telemetry.idl"),
                 sdk=digest(component("sdk")), generator=digest(component("generator")))
    signature = hashlib.sha256(json.dumps(facts, sort_keys=True).encode()).hexdigest()
    return f"dds-{system}-drivers-v1-{signature}"


def programs(windows):
    for tree in ("build-static", "before-static", "build", "before-dynamic"):
        names = ("static_XTYPES", "static_TRADITIONAL") if tree.endswith("-static") else ("vendor_access",)
        for name in names:
            yield Path(tree) / "benchmarks/vendors" / (name + (".exe" if windows else ""))


def check_path(path):
    for part in (path, *path.parents):
        if part.is_symlink() or getattr(part, "is_junction", lambda: False)():
            raise ValueError(f"unexpected link: {part}")


def files(base, windows):
    paths = set(programs(windows))
    if not windows:
        paths.add(Path("build/alloc.so"))
    if windows:
        # Preserve vcpkg's app-local runtime dependencies where present.
        for folder in {p.parent for p in paths}:
            paths.update(folder / p.name for p in (base / folder).iterdir()
                         if p.suffix.lower() == ".dll")
    for relative in paths:
        path = base / relative
        check_path(path)
        if not path.is_file() or not path.stat().st_size or (not windows and not os.access(path, os.X_OK)):
            raise ValueError(f"invalid benchmark file: {path}")
    return paths


def save(key, windows):
    paths = files(Path("."), windows)
    check_path(CACHE)
    if CACHE.exists():
        shutil.rmtree(CACHE)
    for relative in paths:
        target = PAYLOAD / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(relative, target)
    index = describe(key, [PAYLOAD])
    index["compiled_sha"] = os.environ["GITHUB_SHA"]
    INDEX.write_text(json.dumps(index, sort_keys=True), encoding="utf-8")


def restore(key, windows):
    """Validate the entire payload before installing any driver on the runner."""
    installed = []
    try:
        check_path(INDEX)
        saved = json.loads(INDEX.read_bytes())
        if not isinstance(saved, dict):
            raise ValueError("invalid driver manifest")
        # The first build predates the explicit compiled_sha field.
        saved.pop("compiled_sha", None)
        paths = files(PAYLOAD, windows)
        actual = describe(key, [PAYLOAD])
        if (saved != actual or set(actual["files"][PAYLOAD.as_posix()]) != {p.as_posix() for p in paths}):
            raise ValueError("driver key, files or hashes changed")
        for path in paths:
            check_path(path)
            if path.exists():
                raise ValueError(f"refusing to overwrite {path}")
        for path in paths:
            path.parent.mkdir(parents=True, exist_ok=True)
            installed.append(path)
            shutil.copy2(PAYLOAD / path, path)
        return True
    except (ValueError, OSError, RuntimeError) as exc:
        for path in installed:
            path.unlink(missing_ok=True)
        print(f"Invalid driver cache, rebuilding ({exc})", file=sys.stderr)
        return False


def emit(target, message):
    with Path(os.environ[target]).open("a", encoding="utf-8") as stream:
        print(message, file=stream)


def main(action):
    key = cache_key()
    if action == "key":
        emit("GITHUB_OUTPUT", "driver_key=" + key)
        return
    if key != os.environ["DRIVER_KEY"]:
        raise ValueError("benchmark build inputs changed")
    windows = os.environ["RUNNER_OS"] == "Windows"
    if action == "save":
        save(key, windows)
        return
    hit = os.getenv("DRIVER_HIT") == "true"
    reused = hit and restore(key, windows)
    emit("GITHUB_OUTPUT", "reused=" + str(reused).lower())
    status = "verified hit" if reused else "invalid, rebuilding" if hit else "miss"
    source = os.environ["GITHUB_SHA"]
    if reused:
        source = json.loads(INDEX.read_bytes()).get("compiled_sha", FIRST_RUNTIME_SHA)
    message = f"Paired benchmark drivers {key} — {status} (compiled {source})"
    print(message)
    with Path("revisions.txt").open("a", encoding="utf-8") as log:
        print(message, file=log)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        emit("GITHUB_STEP_SUMMARY", "- " + message)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("key", "restore", "save"))
    main(parser.parse_args().action)
