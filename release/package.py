# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Package a fresh component install, refusing any unexpected payload."""
from pathlib import Path
import sys
import zipfile
root=Path("stage")
expected={p.relative_to('product').as_posix() for p in Path('product/include').rglob('*.hpp')}
if any('/detail/' in p or 'Impl' in p for p in expected):
    raise ValueError('private header')
expected.update({'bin/dds_xtypes.dll','lib/dds_xtypes.lib'} if sys.platform=='win32' else {'lib/libdds_xtypes.so'})
for filename in ('LICENSE', 'LICENSE.ko.md', 'NOTICE', 'THIRD_PARTY_NOTICES.md'):
    entry = 'share/licenses/dds_xtypes/' + filename
    if (root / entry).read_bytes() != Path(filename).read_bytes():
        raise ValueError('license mismatch: ' + filename)
    expected.add(entry)
actual={p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()}
if actual!=expected:
    raise ValueError(sorted(actual^expected))
with zipfile.ZipFile('sdk.zip','w',zipfile.ZIP_DEFLATED) as z:
    for name in sorted(actual):
        if (root/name).is_symlink() or not (root/name).stat().st_size:
            raise ValueError(name)
        z.write(root/name,name)
with zipfile.ZipFile('sdk.zip') as z:
    if z.testzip() is not None:
        raise ValueError('invalid archive')
    z.extractall('relocated sdk')
print(len(actual),'files verified')
