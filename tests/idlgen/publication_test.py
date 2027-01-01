# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Exercise failures before and during publication without changing user files."""
import os
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "codegen"))
from xtypes_idlgen import publish

with tempfile.TemporaryDirectory() as workspace:
    root = Path(workspace)
    manifest, header, main = (root / name for name in ("manifest", "header", "main"))
    outputs = [(manifest, "new manifest"), (header, "new header"), (main, "new main")]
    manifest.write_bytes(b"prior manifest")
    main.write_bytes(b"prior main")
    original = os.replace
    for position in range(3):
        def fail(source, target):
            if Path(source).name == "new" and target == outputs[position][0]:
                raise PermissionError("injected failure")
            original(source, target)
        with patch("os.replace", fail):
            try:
                publish(outputs)
            except PermissionError:
                pass
            else:
                raise AssertionError("missing failure")
        assert set(root.iterdir()) == {manifest, main}
        assert manifest.read_bytes() == b"prior manifest" and main.read_bytes() == b"prior main"
    header.mkdir()
    try:
        publish(outputs)
    except ValueError:
        pass
    else:
        raise AssertionError("accepted a directory")
    assert manifest.read_bytes() == b"prior manifest"
    header.rmdir()
    publish(outputs)
    assert all(path.read_text() == content for path, content in outputs)
