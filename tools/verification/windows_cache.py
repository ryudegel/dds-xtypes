# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Use only exact Windows dependency and external-codec cache entries."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from vendor_cache import digest, manifest, record, verify

JAR = Path("_fastgen/share/fastddsgen/java/fastddsgen.jar")
EXTERNAL = [Path("build-static/benchmarks/vendors") / f"static_{v}.exe"
            for v in ("FAST", "CYCLONE")]
PACKAGES = ["foonathan-memory[core]:x64-windows", "openssl:x64-windows"]
TOOLS = Path("tools/verification")
BENCH = Path("benchmarks/vendors")


def emit(destination, text):
    with Path(os.environ[destination]).open("a", encoding="utf-8") as out:
        print(text, file=out)


def log(text):
    with open("revisions.txt", "a", encoding="utf-8") as out:
        print(text, file=out)
    print(text)


def key(kind, *facts):
    data = json.dumps(facts, sort_keys=True).encode()
    value = f"dds-windows-{kind}-v1-" + hashlib.sha256(data).hexdigest()
    emit("GITHUB_ENV", f"WIN_{kind.upper()}_KEY={value}")
    log(value)


def version(*args):
    return subprocess.check_output(args, text=True).strip()


def reuse(kind, paths):
    name = "windows-" + kind
    exact = os.environ.get(kind.upper() + "_HIT") == "true"
    valid = exact and verify(name, os.environ[f"WIN_{kind.upper()}_KEY"], paths)
    if not valid:
        # Only the fixed cache paths on this new runner. Never use a partial
        # restore as an overlay for a clean installation.
        for path in paths:
            if path.is_symlink() or path.is_file():
                path.unlink()
            elif path.is_dir():
                shutil.rmtree(path)
        manifest(name).unlink(missing_ok=True)
    emit("GITHUB_ENV", f"WIN_{kind.upper()}_REUSED={str(valid).lower()}")
    outcome = "verified hit" if valid else "miss"
    if exact and not valid:
        outcome = "invalid, rebuilding (evict this key if it recurs)"
    log(f"{name}: {outcome}")
    emit("GITHUB_STEP_SUMMARY", f"- Windows {kind} cache — {outcome}")
    return valid


def save(kind, paths):
    record("windows-" + kind, os.environ[f"WIN_{kind.upper()}_KEY"], paths)


def identify(root, prefix):
    tools = {k: os.environ[k] for k in ("ImageVersion", "RUNNER_ARCH", "VCToolsVersion",
                                        "WindowsSDKVersion", "JAVA_HOME_17_X64")}
    tools["flags"] = {k: os.getenv(k, "") for k in
                      ("CL", "_CL_", "LINK", "CFLAGS", "CXXFLAGS", "LDFLAGS")}
    tools.update(compiler=digest(Path(shutil.which("cl.exe"))), cmake=version("cmake", "--version"),
                 ninja=version("ninja", "--version"), msvc=digest(TOOLS / "windows_msvc.ps1"))
    log(f"Toolchain {tools['VCToolsVersion']} SDK {tools['WindowsSDKVersion']} {tools['RUNNER_ARCH']}")
    toolchain = root / "scripts/buildsystems/vcpkg.cmake"
    key("deps", tools, str(root), digest(root / "vcpkg.exe"), digest(toolchain),
        digest(root / "triplets/x64-windows.cmake"), PACKAGES)
    key("generator", os.environ["FASTDDSGEN_SHA"], tools["JAVA_HOME_17_X64"],
        digest(Path(tools["JAVA_HOME_17_X64"]) / "release"), digest(TOOLS / "windows_vendor_sdk.ps1"))
    # The SDK, app-local dependencies and generated programs need these even
    # when CMake install and Gradle are skipped.
    emit("GITHUB_PATH", root / "installed/x64-windows/bin")
    emit("GITHUB_PATH", prefix / "bin")
    emit("GITHUB_ENV", f"CMAKE_PREFIX_PATH={prefix}")
    emit("GITHUB_ENV", f"CMAKE_TOOLCHAIN_FILE={toolchain}")
    emit("GITHUB_ENV", f"FASTDDSGEN_JAR={JAR.absolute()}")


def dependencies(root, prefix):
    archives = Path(os.environ["RUNNER_TEMP"]) / "vendor-packages"
    reuse("deps", [archives])
    archives.mkdir(exist_ok=True)
    # vcpkg independently matches package ABIs. Install into the current runner,
    # never restore another machine's installed/ directory or package database.
    vcpkg = root / "vcpkg.exe"
    subprocess.run([vcpkg, "install", *PACKAGES], check=True,
                   env=dict(os.environ, VCPKG_BINARY_SOURCES=f"clear;files,{archives},readwrite"))
    log(version(vcpkg, "version"))
    packages = version(vcpkg, "list")
    log(packages)
    if any(archives.rglob("*.zip")):
        save("deps", [archives])
        emit("GITHUB_OUTPUT", "archives=true")
    # Preserve package and ABI records while ignoring their installation order.
    status = (root / "installed/vcpkg/status").read_text(encoding="utf-8")
    key("sdk", os.environ["WIN_DEPS_KEY"], str(prefix), sorted(packages.splitlines()),
        sorted(status.strip().split("\n\n")), digest(TOOLS / "windows_vendor_sdk.ps1"),
        [os.environ[k] for k in ("FASTCDR_SHA", "FASTDDS_SHA", "CYCLONE_SHA")])


def static_key():
    # Includes the prepared IDL, external code generation, build flags and all
    # source inputs of the two independent external targets.
    sources = [BENCH / name for name in (
        "Telemetry.idl", "static_generated.cpp", "cyclone.c", "umaa_values.hpp",
        "probe.hpp", "msvc_observe.hpp", "measurement_count.hpp", "CMakeLists.txt")]
    sources += [Path("CMakeLists.txt"), TOOLS / "windows_vendor.py",
                *sorted(Path("cmake").rglob("*.cmake")), *sorted(Path("benchmarks").rglob("*.cmake"))]
    if Path("benchmarks/CMakeLists.txt").exists():
        sources.append(Path("benchmarks/CMakeLists.txt"))
    key("static", digest(manifest("windows-sdk")), digest(manifest("windows-generator")),
        os.environ["BENCH_UMAA"], {p.as_posix(): digest(p) for p in sources})


def main(stage):
    root = Path(os.environ["VCPKG_INSTALLATION_ROOT"])
    prefix = Path(os.environ["RUNNER_TEMP"]) / "vendor-install"
    if stage == "identify":
        identify(root, prefix)
    elif stage == "dependencies":
        dependencies(root, prefix)
    elif stage == "restore":
        reuse("sdk", [prefix])
        reuse("generator", [JAR])
    elif stage == "ready":
        for p in (JAR, prefix / "bin/idlc.exe", prefix / "bin/ddsc.dll"):
            log(f"{digest(p)}  {p}")
        save("sdk", [prefix])
        save("generator", [JAR])
        static_key()
    elif stage == "static":
        reuse("static", EXTERNAL)
    elif stage == "finish":
        save("static", EXTERNAL)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", choices=("identify", "dependencies", "restore", "ready", "static", "finish"))
    args = parser.parse_args()
    if sys.platform != "win32" or os.getenv("GITHUB_ACTIONS") != "true":
        raise SystemExit("Windows Actions runner required")
    main(args.stage)
