import struct
import unittest
from tools.mesh3dx import read_meshes


def fixture():
    data = bytearray(128 + 248 + 40 + 36 + 55)
    struct.pack_into('<HHIII', data, 0, 1, 1, 3, 1, 0)
    data[128:133] = b'test\0'
    struct.pack_into('<III', data, 376, 3, 1, 0)
    struct.pack_into('<9f', data, 416, 0, 0, 0, 1, 0, 0, 0, 1, 0)
    struct.pack_into('<3H', data, 452, 0, 1, 2)
    return data


class MeshTests(unittest.TestCase):
    def test_triangle(self):
        result = read_meshes(fixture())
        self.assertEqual(result['meshes'][0]['triangles'], [(0, 1, 2)])
        self.assertEqual(result['geometry_end'], 507)

    def test_all_truncations(self):
        data = fixture()
        for end in range(len(data)):
            with self.assertRaises(ValueError, msg=str(end)):
                read_meshes(data[:end])

    def test_invalid_index(self):
        data = fixture()
        struct.pack_into('<H', data, 452, 3)
        with self.assertRaises(ValueError):
            read_meshes(data)

    def test_nonfinite(self):
        data = fixture()
        struct.pack_into('<f', data, 416, float('nan'))
        with self.assertRaises(ValueError):
            read_meshes(data)

    def test_count_mismatch(self):
        data = fixture()
        struct.pack_into('<I', data, 4, 4)
        with self.assertRaises(ValueError):
            read_meshes(data)

    def test_unknown_tail_preserved(self):
        self.assertEqual(read_meshes(fixture() + b'opaque')['unparsed_tail_bytes'], 6)
