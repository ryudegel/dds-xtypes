# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Independent reference for the fixed UMAA 6.0 EXP corpus only."""
from collections import Counter
from pathlib import Path
import re
import sys

declaration = re.compile(
    r"module\s+(?P<module>\w+)\s*\{"
    r"|(?P<kind>enum|struct|union)\s+(?P<name>\w+)\s*"
    r"(?:switch\s*\([^)]+\))?\s*\{[^{}]*\}\s*;"
    r"|typedef\s+[^;]+?\s+(?P<alias>\w+)(?:\[\d+\])?\s*;"
    r"|(?P<end>\})"
)
root = Path(sys.argv[1])
files = sorted(root.rglob("*.idl"))
definitions = {}
for path in files:
    text = re.sub(r"/\*.*?\*/|//[^\n]*|#[^\n]*", "",
                  path.read_text(encoding="utf-8-sig"), flags=re.S)
    scope = []
    for match in declaration.finditer(text):
        if match["module"]:
            scope.append(match["module"])
        elif match["end"]:
            scope.pop()
        else:
            key = "::".join(scope + [match["name"] or match["alias"]])
            if key in definitions:
                raise ValueError(f"Duplicate {key} in {path}")
            definitions[key] = match["kind"] or "alias", path.relative_to(root).as_posix()
    if scope:
        raise ValueError(f"Unclosed module in {path}")
counts = Counter(kind for kind, _ in definitions.values())
if len(files) != 594 or counts != dict(struct=605, enum=97, union=17, alias=139):
    raise ValueError(f"Unexpected corpus {len(files)} files, {counts}")
for name, (kind, path) in sorted(definitions.items()):
    print(name, kind, path)
