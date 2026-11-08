import hashlib
from pathlib import Path
import struct
import tempfile
import unittest
from tools.inventory import inventory


class InventoryTests(unittest.TestCase):
    def test_synthetic_installation(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'Messiah.cmp').write_bytes(b'not a known format')
            pe = bytearray(128)
            pe[:2] = b'MZ'
            struct.pack_into('<I', pe, 0x3c, 64)
            pe[64:68] = b'PE\0\0'
            struct.pack_into('<HH', pe, 68, 0x14c, 3)
            (root / 'MessiahD3D.exe').write_bytes(pe)
            (root / 'test.hxx').write_bytes(b'// synthetic\n')
            (root / 'outside').symlink_to('/etc/passwd')
            (root / 'loop').symlink_to(root, target_is_directory=True)
            report = inventory(root)
            self.assertEqual(report['file_count'], 3)
            self.assertEqual(report['errors'], [])
            self.assertEqual(report['skipped'], ['loop', 'outside'])
            self.assertTrue(report['markers']['messiah.cmp'])
            rows = {r['path']: r for r in report['files']}
            self.assertEqual(rows['MessiahD3D.exe']['pe']['machine'], '0x14c')
            self.assertEqual(rows['Messiah.cmp']['signature'], 'unknown')
            self.assertEqual(rows['Messiah.cmp']['sha256'], hashlib.sha256(b'not a known format').hexdigest())
            self.assertEqual(report, inventory(root))

    def test_truncated_pe_is_not_decoded(self):
        with tempfile.TemporaryDirectory() as directory:
            (Path(directory) / 'bad.exe').write_bytes(b'MZ')
            self.assertNotIn('pe', inventory(directory)['files'][0])

    def test_missing_directory_rejected(self):
        with self.assertRaises(ValueError):
            inventory('/nonexistent-messiah-test-directory')


if __name__ == '__main__':
    unittest.main()
