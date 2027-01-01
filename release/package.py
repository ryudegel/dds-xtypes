"""Package a fresh component install, refusing any unexpected payload."""
from pathlib import Path
import sys
import zipfile
root=Path("stage")
expected={p.relative_to('product').as_posix() for p in Path('product/include').rglob('*.hpp')}
if any('/detail/' in p or 'Impl' in p for p in expected):
    raise ValueError('private header')
expected.update({'bin/dds_xtypes.dll','lib/dds_xtypes.lib'} if sys.platform=='win32' else {'lib/libdds_xtypes.so'})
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
