# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Build a private namespace for the existing C++ reference mapping."""
from pathlib import Path
import sys
out = Path(sys.argv[1])
out.mkdir(parents=True, exist_ok=True)
source = Path(__file__).resolve().parents[1] / 'include/dds/core/xtypes'
for header in source.glob('*.hpp'):
    if header.stem in ('Annotations','TypeKind'):
        continue
    code = header.read_text(encoding='utf-8')
    code = code.replace('#include "Annotations.hpp"', '').replace('#include "TypeKind.hpp"', '')
    code = code.replace('namespace dds::core::xtypes {', 'namespace dds::core::runtime {')
    (out/header.name).write_text(code, encoding='utf-8')
