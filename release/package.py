# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Audit a native SDK install and relocate a zip with no private build artifacts."""
import argparse
from collections import Counter
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile


WINDOWS = sys.platform == 'win32'
SO = 'lib/libdds_xtypes.so'
SONAME = SO + '.2'
REAL_SO = SO + '.2.4.0'
DLL = 'bin/dds_xtypes.dll'
NOTICES = ('LICENSE', 'LICENSE.ko.md', 'NOTICE', 'THIRD_PARTY_NOTICES.md')


def public_files(product=Path('product'), core=Path('_core')):
    headers = (product / 'public-headers.txt').read_text(encoding='utf-8').splitlines()
    if not headers or len(headers) != len(set(headers)):
        raise ValueError('empty or duplicate public header list')
    for h in headers:
        if (not re.fullmatch(r'dds/(?:\w+/)*\w+\.hpp', h)
                or '/detail/' in h or 'Impl' in h):
            raise ValueError('invalid public header: ' + h)
    source = product / 'include'
    found = {p.relative_to(source).as_posix() for p in source.rglob('*.hpp')}
    if found != set(headers):
        raise ValueError('unapproved header set: ' + str(sorted(found ^ set(headers))))
    files = {'include/' + h: source / h for h in headers}
    files.update({'share/licenses/dds_xtypes/' + n: Path(n) for n in NOTICES})
    files.update({'share/licenses/dds_cdr/' + n: core / n for n in NOTICES})
    return files


def check_install(root, public):
    binaries = {DLL, 'lib/dds_xtypes.lib'} if WINDOWS else {SO, SONAME, REAL_SO}
    expected = set(public) | binaries
    actual = {p.relative_to(root).as_posix() for p in root.rglob('*')
              if p.is_symlink() or not p.is_dir()}
    if expected != actual:
        raise ValueError(f'{root} unexpected/missing files: {sorted(expected ^ actual)}')
    files = {name: root / name for name in expected}
    # CMake 설치본에는 두 상대 링크가 필요하다. ZIP에만 실파일 두 개를 둔다.
    links = {} if WINDOWS else {SO: SONAME, SONAME: REAL_SO}
    for name, path in files.items():
        if name in links:
            if not path.is_symlink() or os.readlink(path) != files[links[name]].name:
                raise ValueError(f'invalid link: {path}')
        elif path.is_symlink():
            raise ValueError(f'invalid link: {path}')
    for name, path in files.items():
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f'empty or invalid file: {path}')
        if name in public:
            ref = public[name]
            if ref.is_symlink() or path.read_bytes() != ref.read_bytes():
                raise ValueError(f'changed public file: {path}')
    return files


def same_contents(left, right):
    # 같은 경로와 수정 시각으로 다시 설치해도 매번 현재 바이트를 비교한다.
    with left.open('rb') as a, right.open('rb') as b:
        while True:
            chunk = a.read(128 * 1024)
            if chunk != b.read(128 * 1024):
                return False
            if not chunk:
                return True


def compare_installs(stage, compare, public):
    files = check_install(stage, public)
    default = check_install(compare, public)
    # 헤더와 고지는 양쪽 모두 원본과 대조했다. 링크는 동일한 실파일을 가리킨다.
    for name, path in files.items():
        if name not in public and not path.is_symlink() and not same_contents(path, default[name]):
            raise ValueError('different default and shared_sdk installs: ' + name)
    return files


def run(*args):
    return subprocess.check_output(args, errors='replace')


def dumpbin():
    tool = shutil.which('dumpbin')
    if tool:
        return tool
    # A Visual Studio generator does not require a developer command prompt.
    vswhere = Path(os.environ['ProgramFiles(x86)']) / 'Microsoft Visual Studio/Installer/vswhere.exe'
    vs = subprocess.check_output(
        [vswhere, '-latest', '-products', '*', '-requires',
         'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath',
         '-utf8'], encoding='utf-8').strip()
    tools = sorted(Path(vs).glob('VC/Tools/MSVC/*/bin/Hostx64/x64/dumpbin.exe')) if vs else []
    if not tools:
        raise FileNotFoundError('MSVC dumpbin.exe required for SDK export check')
    return tools[-1]


def check_exports(library):
    if WINDOWS:
        output = run(dumpbin(), '/NOLOGO', '/EXPORTS', '/DEPENDENTS', library)
        exports = sorted(re.findall(r'^\s*\d+\s+[\da-f]+\s+[\da-f]+\s+(\S+)',
                                    output, re.MULTILINE | re.IGNORECASE))
    else:
        output = run('readelf', '-dW', library)
        if not re.search(r'\(SONAME\).*\[libdds_xtypes\.so\.2\]', output):
            raise ValueError('wrong SDK SONAME')
        names = run('nm', '-D', '--defined-only', '-C', library)
        exports = sorted(line.split(maxsplit=2)[2] for line in names.splitlines() if line.strip())
        for name in exports:
            if name == 'DDS_XTYPES_2.4':
                continue
            if not name.endswith('@@DDS_XTYPES_2.4') or not (
                    name.startswith(('dds_xtypes_abi_version@@', 'dds::core::xtypes::',
                                     'dds::xtypes::extensions::', 'dds::xtypes::frontend::',
                                     'dds::xtypes::traditional::', 'dds::xtypes::wire::'))
                    or 'dds::core::xtypes::DynamicData::value<' in name
                    or 'dds::xtypes::extensions::to_modern_union<' in name):
                raise ValueError('unexpected SDK export: ' + name)
    if any(name in output.lower() for name in ('libxml2', 'tinyxml', 'dds_xtypes_internal')):
        raise ValueError('private SDK dependency')
    for symbol in ('dds_xtypes_abi_version', 'load_xml_document', 'load_xml_file', 'ParserContext'):
        if not any(symbol in name for name in exports):
            raise ValueError('missing SDK export: ' + symbol)
    for name in exports:
        if any(token in name for token in ('xtypes_test_deny_allocation', 'DynamicTypeImpl',
                                           'DynamicDataImpl', 'DynamicTypeBuilderImpl',
                                           'DynamicTypeMemberImpl')):
            raise ValueError('private SDK export: ' + name)
    return exports


def compare_exports(stage, reference, reports=Path('private-symbols')):
    # B53의 고지 목록은 다르므로 두 설치본의 런타임만 같은 도구로 검사한다.
    binary = DLL if WINDOWS else REAL_SO
    if (stage / binary).samefile(reference / binary):
        raise ValueError('expected independently built SDK libraries')
    reports.mkdir(exist_ok=True)

    def inventory(root, prefix):
        library = root / binary
        names = check_exports(library)
        (reports / (prefix + 'exports.txt')).write_text('\n'.join(names) + '\n', encoding='utf-8')
        if not WINDOWS:
            # C++ 생성자·소멸자처럼 역변환한 이름이 같아도 실제 링크 이름은 다를 수 있다.
            raw = run('nm', '-D', '--defined-only', '--no-demangle', library)
            symbols = sorted(line.split(maxsplit=2)[2] for line in raw.splitlines() if line.strip())
            if len(symbols) != len(names):
                raise ValueError('incomplete ELF export inventory')
            names = symbols
            (reports / (prefix + 'raw-exports.txt')).write_text('\n'.join(names) + '\n', encoding='utf-8')
        return Counter(names)

    before = inventory(reference, 'b53-')
    after = inventory(stage, '')
    if before != after:
        raise ValueError(f'SDK exports differ from B53, removed {before-after}, added {after-before}')
    print(sum(after.values()), 'SDK exports match reference installation')


def package(stage, compare, destination, core=Path('_core')):
    public = public_files(core=core)
    files = (check_install(stage, public) if compare is None
             else compare_installs(stage, compare, public))
    if destination.is_symlink() or (destination.exists() and any(destination.iterdir())):
        raise ValueError(f'relocation directory must be empty: {destination}')

    private = Path('private-symbols')
    private.mkdir(exist_ok=True)
    exports = check_exports(files[DLL if WINDOWS else REAL_SO])
    (private / 'exports.txt').write_text('\n'.join(exports) + '\n', encoding='utf-8')
    with tempfile.TemporaryDirectory() as tmp:
        if not WINDOWS:
            # Preserve the build and install trees. ZIP links do not survive all
            # extractors, so ship real ELF files for both linking and loading.
            original = files.pop(REAL_SO)
            debug = private / (Path(SONAME).name + '.debug')
            runtime = Path(tmp) / Path(SONAME).name
            subprocess.run(['objcopy', '--only-keep-debug', original, debug], check=True)
            subprocess.run(['objcopy', '--strip-unneeded', '--add-gnu-debuglink=' + str(debug),
                            original, runtime], check=True)
            if check_exports(runtime) != exports:
                raise ValueError('strip changed SDK exports')
            files[SO] = files[SONAME] = runtime
        with zipfile.ZipFile('sdk.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
            for name, path in sorted(files.items()):
                archive.write(path, name)
        with zipfile.ZipFile('sdk.zip') as archive:
            if archive.namelist() != sorted(files) or archive.testzip() is not None:
                raise ValueError('invalid SDK archive')
            archive.extractall(destination)
        for name, path in files.items():
            if not same_contents(path, destination / name):
                raise ValueError('relocation mismatch: ' + name)
    print(len(files), 'SDK files verified,', len(exports), 'dynamic symbols checked')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--compare', type=Path, help='also verify the unfiltered install prefix')
    mode.add_argument('--compare-exports', type=Path, help='compare stage exports with a B53 installation only')
    parser.add_argument('--core', type=Path, default=Path('_core'), help='CDR source used by CMake')
    args = parser.parse_args()
    if args.compare_exports is not None:
        compare_exports(Path('stage'), args.compare_exports)
    else:
        package(Path('stage'), args.compare, Path('relocated sdk'), args.core)
