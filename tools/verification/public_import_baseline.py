# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Use the same scoped file provider in the historical paired checkout."""
from pathlib import Path
import hashlib
import shutil
import sys


def prepare(control):
    # The pinned baseline predates thread-local configuration. Scope the
    # overlay to its compatibility slot and the new frontend header only.
    for name in ("detail/ExternalTypeSource.hpp", "frontend/LocalTypeImport.hpp"):
        src = Path("include/dds/xtypes") / name
        dst = control / src
        old = hashlib.sha256(dst.read_bytes()).hexdigest() if dst.exists() else "absent"
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, dst)
        print("Common import adapter", name, old, "->", hashlib.sha256(dst.read_bytes()).hexdigest())


if __name__ == "__main__":
    prepare(Path(sys.argv[1]))
