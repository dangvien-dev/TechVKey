"""Kiểm thử release_tools.py. Chạy: python -m unittest discover -s .github/scripts -v"""
import shutil
import tempfile
import unittest
import zipfile
from pathlib import Path

import release_tools as rt

REPO = Path(__file__).resolve().parents[2]


def make_root():
    """Bản sao version.json và OpenKey.rc thật vào thư mục tạm."""
    root = Path(tempfile.mkdtemp())
    (root / rt.RC_FILE).parent.mkdir(parents=True)
    shutil.copy(REPO / rt.VERSION_JSON, root / rt.VERSION_JSON)
    shutil.copy(REPO / rt.RC_FILE, root / rt.RC_FILE)
    return root


class BumpTests(unittest.TestCase):
    def setUp(self):
        self.root = make_root()
        self.addCleanup(shutil.rmtree, self.root, ignore_errors=True)

    def read(self, rel):
        return (self.root / rel).read_text(encoding='utf-8')

    def next_patch(self):
        """Phiên bản kế tiếp so với bản đang ghi trong version.json (test không phụ thuộc vào số phiên bản hiện tại)."""
        a, b, c = rt.current_win_version(self.read(rt.VERSION_JSON))
        return (a, b, c + 1)

    def test_version_code_layout_matches_the_app(self):
        # OpenKeyHelper::getVersionNumber: major | minor << 8 | build << 16
        self.assertEqual(rt.version_code((2, 0, 2)), 131074)
        self.assertEqual(rt.version_code((2, 0, 6)), 393218)
        self.assertEqual(rt.version_code((2, 1, 0)), 258)

    def test_bump_writes_json_and_rc(self):
        parts = self.next_patch()
        version = '%d.%d.%d' % parts
        macos_block = rt.WIN_BLOCK.sub('', self.read(rt.VERSION_JSON))  # mọi thứ ngoài số của latestWinVersion
        code = rt.cmd_bump(version, self.root)
        self.assertEqual(code, rt.version_code(parts))
        js = self.read(rt.VERSION_JSON)
        self.assertIn('"versionName": "%s"' % version, js)
        self.assertIn('"versionCode": %d' % code, js)
        self.assertEqual(rt.WIN_BLOCK.sub('', js), macos_block)  # mục macOS và định dạng file không đổi
        rc = self.read(rt.RC_FILE)
        for line in (' FILEVERSION %d,%d,%d,0' % parts, ' PRODUCTVERSION %d,%d,%d,0' % parts,
                     'VALUE "FileVersion", "%s.0"' % version, 'VALUE "ProductVersion", "%s.0"' % version):
            self.assertIn(line, rc)

    def test_bump_rejects_bad_input_and_leaves_files_alone(self):
        before = (self.read(rt.VERSION_JSON), self.read(rt.RC_FILE))
        current = '%d.%d.%d' % rt.current_win_version(before[0])
        for bad in (current, '0.0.1', '2.0', '2.0.256', '2.0.6; rm -rf /', 'v2.0.7', '', '02.0.6', ' 2.0.7', '2.0.7\n'):
            with self.subTest(version=bad):
                with self.assertRaises(rt.ReleaseError):
                    rt.cmd_bump(bad, self.root)
        self.assertEqual(before, (self.read(rt.VERSION_JSON), self.read(rt.RC_FILE)))

    def test_cannot_release_the_same_version_twice(self):
        version = '%d.%d.%d' % self.next_patch()
        rt.cmd_bump(version, self.root)
        with self.assertRaises(rt.ReleaseError):
            rt.cmd_bump(version, self.root)


class PackageTests(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.root, ignore_errors=True)
        for i, (src, _, _) in enumerate(rt.PACKAGE_FILES):
            f = self.root / src
            f.parent.mkdir(parents=True, exist_ok=True)
            f.write_bytes(b'MZ' + bytes([i]) * 64)  # mỗi file một nội dung để kiểm tra đúng file vào đúng tên

    def test_zip_name_and_layout_match_the_updater(self):
        new_zip, legacy_zip = rt.cmd_package('2.0.6', self.root / 'dist', self.root)
        self.assertEqual(new_zip.name, 'TechVKey2.0.6-Windows.zip')  # TechVKeyUpdate.exe tải đúng tên này
        self.assertEqual(sorted(zipfile.ZipFile(new_zip).namelist()),
                         ['TechVKey32.exe', 'TechVKey64.exe', 'TechVKeyUpdate.exe'])

    def test_legacy_zip_keeps_the_names_old_updaters_expect(self):
        # OpenKeyUpdate.exe của bản 2.0.10 trở xuống tải OpenKey<ver>-Windows.zip và lấy OpenKey64.exe ở gốc zip
        new_zip, legacy_zip = rt.cmd_package('2.0.6', self.root / 'dist', self.root)
        self.assertEqual(legacy_zip.name, 'OpenKey2.0.6-Windows.zip')
        self.assertEqual(sorted(zipfile.ZipFile(legacy_zip).namelist()),
                         ['OpenKey32.exe', 'OpenKey64.exe', 'OpenKeyUpdate.exe'])
        # cùng nội dung, chỉ khác tên
        with zipfile.ZipFile(new_zip) as zn, zipfile.ZipFile(legacy_zip) as zl:
            for _, new_name, old_name in rt.PACKAGE_FILES:
                self.assertEqual(zn.read(new_name), zl.read(old_name))

    def test_rejects_missing_or_non_executable_output(self):
        (self.root / rt.PACKAGE_FILES[0][0]).write_bytes(b'not an exe')
        with self.assertRaises(rt.ReleaseError):
            rt.cmd_package('2.0.6', self.root / 'dist', self.root)
        (self.root / rt.PACKAGE_FILES[0][0]).unlink()
        with self.assertRaises(rt.ReleaseError):
            rt.cmd_package('2.0.6', self.root / 'dist', self.root)


if __name__ == '__main__':
    unittest.main()
