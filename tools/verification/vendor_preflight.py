# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Resolve runtime imports before the first timed worker is launched."""
import os
from pathlib import Path
import re
import subprocess


def linux(files, env):
    failures = []
    for path in files:
        info = subprocess.run(["ldd", str(path)], env=dict(env, LC_ALL="C"),
                              capture_output=True, text=True)
        output = info.stdout + info.stderr
        missing = [s.strip() for s in output.splitlines() if "not found" in s]
        if info.returncode or missing:
            failures.append(f"{path}: " + (", ".join(missing) or output.strip()))
    if failures:
        raise ValueError("Linux runtime dependencies missing\n" + "\n".join(failures))


def windows(files, env):
    # Use the MSVC dependency reader without starting any benchmark process.
    # Windows os.environ is case-insensitive. Its plain dict copy is not.
    env = {name.upper(): value for name, value in env.items()}
    finder = Path(env["PROGRAMFILES(X86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    vs = subprocess.check_output([finder, "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
        text=True).strip()
    dump = max(Path(vs).glob("VC/Tools/MSVC/*/bin/Hostx64/x64/dumpbin.exe"))
    system = Path(env["SYSTEMROOT"]) / "System32"
    dirs = [Path(d) for d in env["PATH"].split(os.pathsep) if d]
    pending = list(files)
    checked = set()
    while pending:
        path = pending.pop()
        if path in checked:
            continue
        checked.add(path)
        info = subprocess.check_output([dump, "/nologo", "/dependents", path],
                                       text=True, errors="replace")
        for dll in re.findall(r"^\s*([\w.+-]+\.dll)\s*$", info, re.I | re.M):
            if dll.lower().startswith(("api-ms-", "ext-ms-")) or (system / dll).is_file():
                continue
            found = next((p / dll for p in [path.parent, *dirs] if (p / dll).is_file()), None)
            if found is None:
                raise ValueError(f"{path}: missing {dll}")
            pending.append(found)


def check(programs, build, alloc, env):
    if os.name == "nt":
        windows(programs, env)
    else:
        linux([*programs, build / alloc], env)
    print("Runtime dependency check passed:", len(programs), "workers", flush=True)
