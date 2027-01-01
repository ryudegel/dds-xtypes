# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Build a downstream consumer against only the staged distribution."""
from pathlib import Path
import os
import subprocess
import sys

sys.path.insert(0, 'tests/umaa')
import perf

def run(*args):
    subprocess.run(args,check=True)

perf.prepare()
prefix = Path('stage').resolve()
options = ['-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_STANDARD=17']
if os.name == 'nt':
    tools = Path(os.environ['VCPKG_INSTALLATION_ROOT'])
    options += ['-A','x64',f'-DCMAKE_TOOLCHAIN_FILE={tools}/scripts/buildsystems/vcpkg.cmake']
run('cmake','-S','.','-B','build',*options,'-DXTYPES_ENABLE_XML_FRONTEND=ON',
    '-DXTYPES_ENABLE_PSM2012_PREVIEW=ON','-DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON')
run('cmake','--build','build','--config','Release','--parallel','4',
    '--target','xtypes_preview_runtime','xtypes_xml_frontend')
for component in ('traditional_preview','psm2012_preview','xml_frontend'):
    run('cmake','--install','build','--config','Release','--prefix',prefix,'--component',component)
run('cmake','-S','tests/public_import','-B','consumer',*options,f'-DCMAKE_PREFIX_PATH={prefix}')
run('cmake','--build','consumer','--config','Release','--parallel','2')
run(next(Path('consumer').rglob('public_import.exe' if os.name=='nt' else 'public_import')))
