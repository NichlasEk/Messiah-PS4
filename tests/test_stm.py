import struct
import tempfile
import unittest
from pathlib import Path
from tools.stm import Stm, resolve_external


def fixture(payload=b'\xfe\x07\x02\x08\x09'):
    return struct.pack('<6I',1,2,2,792,24,0) + bytes(768) + payload


class StmTests(unittest.TestCase):
    def test_literal_and_repeat(self):
        self.assertEqual(Stm(fixture()).frame(0), bytes([7,7,8,9]))

    def test_truncated_and_bad_runs(self):
        data=fixture()
        for end in range(len(data)):
            with self.assertRaises(ValueError):
                Stm(data[:end]).frame(0)
        for payload in [b'\0',b'\xfb\x01',b'\x05abcde',b'\x01a',b'\xfe']:
            with self.assertRaises(ValueError):
                Stm(fixture(payload)).frame(0)

    def test_offsets_and_frame_index(self):
        data=bytearray(fixture())
        struct.pack_into('<I',data,20,1)
        with self.assertRaises(ValueError):Stm(data)
        with self.assertRaises(ValueError):Stm(fixture()).frame(-1)
        with self.assertRaises(ValueError):Stm(fixture()).frame(1)

    def test_case_insensitive_local_resolution(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            target=root/'Mixed.STM';target.write_bytes(fixture())
            self.assertEqual(resolve_external(root/'model.3dx',b'PC\\3DXPRJ\\MIXED.STM\0'),target)
            for raw in [b'PC\\3DXPRJ\\missing.STM\0',b'C:\\Mixed.STM\0',b'..\\Mixed.STM\0',b'PC\\3DXPRJ\\..\\Mixed.STM\0',b'PC\\3DXPRJ\\Mixed.STM',b'PC\\3DXPRJ\\Mixed.STM\0junk\0']:
                with self.assertRaises(ValueError):resolve_external(root/'model.3dx',raw)
