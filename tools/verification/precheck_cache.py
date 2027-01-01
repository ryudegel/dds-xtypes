# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exact Linux precheck outputs. Never restore build rules, test results or scripts."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

CACHE = Path(".precheck-cache")
BUILD = Path("build")
ADAPTER = Path("adapters/dds_cdr")
GEN = Path("tools/codegen")
WORKFLOW = Path(".github/workflows/xtypes-r23-verification.yml")


def outputs(job):
    if job == "shapes":
        return {Path("omg_shapes_test")}, set()
    if job != "idlgen":
        raise ValueError(job)
    programs = {Path("native_binding_data_reference_test")}
    programs.update(ADAPTER / name for name in (
        "native_dynamic_codec_test", "native_dynamic_codec_extended_test",
        "complete_xcdr2_test", "psm_dynamic_codec_test", "generated_static_consumer"))
    data = {Path("bench/AccessTypes.hpp"), Path("bench/binding_calls.cpp")}
    for mode in ("traditional", "modern"):
        programs.update(GEN / (prefix + mode) for prefix in ("idlgen_", "python_idl_"))
        data.update(GEN / mode / name for name in (
            "Telemetry.hpp", "BlockSupport.hpp", "OctetSupport.hpp"))
        data.update(GEN / "python" / mode / name for name in (
            "Telemetry.xml", "Telemetry.json", "TelemetryPython.hpp", "Device.hpp",
            "xtypes_generated.hpp", "xtypes_metadata.hpp"))
    for stem in ("Classic", "Modern", "Choice", "Bound", "BoundChoice", "BoundArray", "BoundOctets"):
        for directory in (ADAPTER / "generated_static", Path("fixture")):
            data.add(directory / f"Type_{stem}.hpp")
    return programs, data


def command(*args):
    return subprocess.check_output(args).decode().strip()


def source_key(job, entries, workflow):
    # The gate, trial counts and downstream comparison jobs do not compile these targets.
    lines = workflow.split(f"\n  {job}:\n", 1)[1].splitlines()
    body = []
    for line in lines:
        if line.strip() and not line.startswith("    "):
            break
        body.append(line)
    if not body:
        raise ValueError("missing build recipe")
    # Skipping apt when the package is installed produces the same build
    # recipe. The actual libxml2 package versions remain in the environment key.
    recipe = "\n".join(body).replace(
        "dpkg -s libxml2-dev | grep -qx 'Status[:] install ok installed' || (sudo apt-get update && sudo apt-get install -y libxml2-dev)",
        "sudo apt-get update && sudo apt-get install -y libxml2-dev")
    h = hashlib.sha256(recipe.encode())
    for row in entries.split(b"\0"):
        if not row:
            continue
        path = row.split(b"\t", 1)[1]
        if path.startswith((b".github/workflows/", b"tools/verification/")) or path.endswith(b".md") or path in (
                b"DEVELOPMENT_BATCH_STATUS.tsv", b"design/r2_3/DESIGN_CHANGE_REGISTER_R23.tsv"):
            continue
        if job == "shapes" and path.startswith((b"tools/codegen/", b"benchmarks/", b"tests/idlgen/")):
            continue
        h.update(b"\0" + row)
    return h.hexdigest()


def key(job):
    tree = subprocess.check_output(["git", "ls-tree", "-rz", "HEAD"])
    dependency = "_core" if job == "idlgen" else "_shapes"
    facts = {k: os.environ.get(k, "") for k in (
        "ImageVersion", "RUNNER_OS", "RUNNER_ARCH", "CC", "CXX", "CFLAGS", "CXXFLAGS",
        "LDFLAGS", "CMAKE_PREFIX_PATH", "CMAKE_TOOLCHAIN_FILE", "CPATH", "LIBRARY_PATH")}
    if not all(facts[name] for name in ("ImageVersion", "RUNNER_OS", "RUNNER_ARCH")):
        raise ValueError("incomplete runner identity")
    facts.update(source=source_key(job, tree, WORKFLOW.read_text()), workspace=str(Path.cwd()),
                 dependency=command("git", "-C", dependency, "rev-parse", "HEAD"),
                 compiler=command("c++", "--version"), target=command("c++", "-dumpmachine"),
                 cmake=command("cmake", "--version"), python=sys.version,
                 builder=command("ninja" if job == "idlgen" else "make", "--version"),
                 packages=command("dpkg-query", "-W", "libxml2*", "libstdc++*", "libc6*", "zlib1g*"))
    return f"xtypes-{job}-v1-" + hashlib.sha256(json.dumps(facts, sort_keys=True).encode()).hexdigest()


def inventory(root, job, identity):
    programs, data = outputs(job)
    hashes = {}
    for path in sorted(programs | data):
        file = root / path
        if (file.resolve() != root.resolve() / path or not file.is_file() or
                not file.stat().st_size or (path in programs and not os.access(file, os.X_OK))):
            raise ValueError(f"invalid output: {path}")
        with file.open("rb") as stream:
            digest = hashlib.sha256()
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(block)
            hashes[str(path)] = digest.hexdigest()
    return {"key": identity, "files": hashes}


def transfer(source, destination, job):
    programs, data = outputs(job)
    for path in sorted(programs | data):
        target = destination / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / path, target)
        target.chmod(0o755 if path in programs else 0o644)


def stage(job, identity):
    index = inventory(BUILD, job, identity)
    transfer(BUILD, CACHE, job)
    (CACHE / "index.json").write_text(json.dumps(index, sort_keys=True))


def restore(job, identity):
    try:
        index = json.loads((CACHE / "index.json").read_text())
        if inventory(CACHE, job, identity) != index:
            raise ValueError("cache identity or content mismatch")
    except (ValueError, OSError, RuntimeError) as error:
        print(f"Cache miss: {error}")
        return False
    transfer(CACHE, BUILD, job)
    return True


if __name__ == "__main__":
    action, job = sys.argv[1:]
    if action == "stage":
        stage(job, os.environ["CACHE_KEY"])
    elif action == "key":
        with open(os.environ["GITHUB_OUTPUT"], "a") as out:
            print("key=" + key(job), file=out)
    elif action == "restore":
        hit = restore(job, os.environ["CACHE_KEY"])
        with open(os.environ["GITHUB_OUTPUT"], "a") as out:
            print("hit=" + str(hit).lower(), file=out)
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as summary:
            print(job, "— verified cache hit" if hit else "— rebuilding", file=summary)
    else:
        raise ValueError(action)
