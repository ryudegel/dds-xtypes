"""Cache paired UMAA drivers independently of the runtime measurement plan."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import sys

from vendor_cache import describe, digest, manifest


CACHE = Path(".vendor-cache/drivers")
PAYLOAD = CACHE / "bin"
INDEX = CACHE / "index.json"


def cache_key():
    # Both SDK manifests already bind the toolchain, flags, vendor revisions
    # and installed files. The two product revisions bind build recipes too.
    facts = {name: os.environ[name] for name in (
        "RUNNER_OS", "RUNNER_ARCH", "ImageVersion", "GITHUB_SHA", "BASELINE_SHA",
        "CORE_SHA", "BENCH_UMAA", "CMAKE_PREFIX_PATH")}
    system = facts["RUNNER_OS"].lower()
    if system not in ("windows", "linux") or facts["BENCH_UMAA"] != "ON" or not all(facts.values()):
        raise ValueError("expected complete UMAA benchmark build environment")
    facts.update(workspace=str(Path.cwd()), idl=digest(Path("benchmarks/vendors/Telemetry.idl")),
                 sdk=digest(manifest(system + "-sdk")),
                 generator=digest(manifest(system + "-generator")))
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
    INDEX.write_text(json.dumps(describe(key, [PAYLOAD]), sort_keys=True), encoding="utf-8")


def restore(key, windows):
    """Validate the entire payload before installing any driver on the runner."""
    installed = []
    try:
        check_path(INDEX)
        saved = json.loads(INDEX.read_bytes())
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
    message = f"Paired benchmark drivers {key} — {status}"
    print(message)
    with Path("revisions.txt").open("a", encoding="utf-8") as log:
        print(message, file=log)
    if os.getenv("GITHUB_STEP_SUMMARY"):
        emit("GITHUB_STEP_SUMMARY", "- " + message)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("key", "restore", "save"))
    main(parser.parse_args().action)
