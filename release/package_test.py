# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Run from the repository root after installing shared_sdk into stage."""
from pathlib import Path
import shutil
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

    @unittest.skipIf(package.WINDOWS, 'ELF only')
    def test_bad_symlink(self):
        link = self.stage / package.SONAME
        link.unlink()
        link.symlink_to('../outside.so')
        with self.assertRaisesRegex(ValueError, 'invalid link'):
            package.check_install(self.stage, self.public)


if __name__ == '__main__':
    unittest.main()
