# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Run from the repository root after installing shared_sdk into stage."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import package


class PackageTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.public = package.public_files()
        self.stage = shutil.copytree('stage', self.root / 'stage', symlinks=True)
        package.check_install(self.stage, self.public)

    def test_unapproved_source_header(self):
        product = self.root / 'product'
        shutil.copytree('product/include', product / 'include')
        shutil.copyfile('product/public-headers.txt', product / 'public-headers.txt')
        (product / 'include/dds/Experimental.hpp').write_text('#pragma once')
        with self.assertRaisesRegex(ValueError, 'unapproved header set'):
            package.public_files(product)

    def test_modified_header(self):
        (self.stage / 'include/dds/xtypes/Values.hpp').write_text('#pragma once')
        with self.assertRaisesRegex(ValueError, 'changed public file'):
            package.check_install(self.stage, self.public)

    def test_modified_license(self):
        (self.stage / 'share/licenses/dds_xtypes/LICENSE').write_text('wrong')
        with self.assertRaisesRegex(ValueError, 'changed public file'):
            package.check_install(self.stage, self.public)

    def test_missing_header(self):
        (self.stage / 'include/dds/xtypes/Values.hpp').unlink()
        with self.assertRaisesRegex(ValueError, 'unexpected/missing files'):
            package.check_install(self.stage, self.public)

    def test_extra_artifact(self):
        (self.stage / 'lib/dds_xtypes.pdb').write_text('private')
        with self.assertRaisesRegex(ValueError, 'unexpected/missing files'):
            package.check_install(self.stage, self.public)

    def test_consumer_windows_paths(self):
        # PowerShell's working directory may contain "\a" before a POSIX suffix.
        # Exercise the real consumer configure step on both runner platforms.
        checkout = self.root / 'a checkout'
        checkout.mkdir()
        self.stage.rename(checkout / 'relocated sdk')
        previous = checkout / '_previous'
        shutil.copytree('release', previous / 'release')
        shutil.copytree('product/include', previous / 'product/include')
        prefix = str(self.root) + r'\a checkout'
        # First isolate the previous source path, then use mixed paths for both.
        for name, sdk in [('prior', (checkout / 'relocated sdk').as_posix()),
                          ('both', f'{prefix}/relocated sdk')]:
            with self.subTest(paths=name):
                subprocess.run(['cmake', '-S', 'release', '-B', str(self.root / name),
                                f'-DSDK={sdk}', f'-DPREVIOUS_SDK={prefix}/_previous'],
                               check=True)

    @unittest.skipIf(package.WINDOWS, 'ELF only')
    def test_bad_symlink(self):
        link = self.stage / package.SONAME
        link.unlink()
        link.symlink_to('../outside.so')
        with self.assertRaisesRegex(ValueError, 'invalid link'):
            package.check_install(self.stage, self.public)

    @unittest.skipIf(package.WINDOWS, 'ELF only')
    def test_copied_library_instead_of_link(self):
        for name in (package.SO, package.SONAME):
            with self.subTest(name=name):
                link = self.stage / name
                target = os.readlink(link)
                link.unlink()
                shutil.copyfile(self.stage / package.REAL_SO, link)
                try:
                    with self.assertRaisesRegex(ValueError, 'invalid link'):
                        package.check_install(self.stage, self.public)
                finally:
                    link.unlink()
                    link.symlink_to(target)

    @unittest.skipIf(package.WINDOWS, 'ELF only')
    def test_link_bypasses_soname(self):
        link = self.stage / package.SO
        link.unlink()
        link.symlink_to(Path(package.REAL_SO).name)
        with self.assertRaisesRegex(ValueError, 'invalid link'):
            package.check_install(self.stage, self.public)

    def test_binary_comparison_rechecks_contents(self):
        # 크기와 수정 시각이 같아도 재검사에서 변경을 감지해야 한다.
        other = shutil.copytree(self.stage, self.root / 'other', symlinks=True)
        binary = other / (package.DLL if package.WINDOWS else package.REAL_SO)
        before = binary.stat()
        package.compare_installs(self.stage, other, self.public)
        with binary.open('r+b') as stream:
            stream.seek(-1, os.SEEK_END)
            last = stream.read(1)
            stream.seek(-1, os.SEEK_END)
            stream.write(bytes([last[0] ^ 1]))
        os.utime(binary, ns=(before.st_atime_ns, before.st_mtime_ns))
        with self.assertRaisesRegex(ValueError, 'different default and shared_sdk'):
            package.compare_installs(self.stage, other, self.public)


if __name__ == '__main__':
    unittest.main()
