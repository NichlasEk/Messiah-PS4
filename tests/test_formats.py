import struct
import unittest
from tools.formats import read_index, read_scene


class FormatTests(unittest.TestCase):
    def test_index_bounds(self):
        r = bytearray(128)
        r[:6] = b'a.wav\0'
        struct.pack_into('<II', r, 120, 10, 20)
        self.assertEqual(read_index(r, 30)[0]['offset'], 10)
        with self.assertRaises(ValueError):
            read_index(r, 29)
        with self.assertRaises(ValueError):
            read_index(r[:-1], 30)
        struct.pack_into('<II', r, 120, 0xffffffff, 2)
        with self.assertRaises(ValueError):
            read_index(r, 30)

    def test_scene_layout(self):
        r = bytearray(44)
        struct.pack_into('<HHI', r, 0, 1, 127, 0)
        r[12:18] = b'a.3dx\0'
        self.assertEqual(read_scene(r)['entries'][0]['name'], 'a.3dx')
        with self.assertRaises(ValueError):
            read_scene(r[:-1])
        struct.pack_into('<I', r, 8, 2)
        with self.assertRaises(ValueError):
            read_scene(r)

    def test_unterminated_name(self):
        r = bytearray(b'A' * 128)
        struct.pack_into('<II', r, 120, 0, 1)
        with self.assertRaises(ValueError):
            read_index(r, 1)


if __name__ == '__main__':
    unittest.main()
