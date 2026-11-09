import struct
import tempfile
import unittest
from pathlib import Path
import numpy as np
from PIL import Image
from tools.mesh3dx import read_textures, world_vertices
from tools.view_set import render


def resource_fixture():
    data = bytearray(128 + 56 + 8 + 768 + 4)
    struct.pack_into('<HH', data, 16, 1, 1)
    struct.pack_into('<I', data, 48, 4)
    data[128:132] = b'tex\0'
    struct.pack_into('<3H', data, 148, 2, 2, 8)
    data[-4:] = bytes([0, 1, 2, 3])
    return data


class SetTests(unittest.TestCase):
    def test_transform_rotation_translation(self):
        mesh = {'vertices': [(2, 3, 4)], 'position': (10, 20, 30),
                'matrix': (0, 1, 0, -1, 0, 0, 0, 0, 1)}
        self.assertEqual(world_vertices(mesh), [(7, 22, 34)])

    def test_texture_payload(self):
        result = read_textures(resource_fixture(), 128)
        self.assertEqual(result['textures'][0]['pixels'], bytes([0, 1, 2, 3]))
        self.assertEqual(len(result['palettes'][0]), 768)

    def test_texture_truncations(self):
        data = resource_fixture()
        for end in range(len(data)):
            with self.assertRaises(ValueError):
                read_textures(data[:end], 128)

    def test_external_name_block(self):
        raw = b'PC\\3DXPRJ\\TEST.STM\0'
        data = bytearray(128 + 56)
        struct.pack_into('<H', data, 16, 1)
        data[128+54] = 1
        struct.pack_into('<I', data, 128+48, len(raw))
        data.extend(raw)
        self.assertEqual(read_textures(data, 128)['textures'][0]['external_data'], raw)
        with self.assertRaises(ValueError):read_textures(data[:-1], 128)

    def test_palette_bounds(self):
        data = resource_fixture()
        struct.pack_into('<h', data, 128+34, 1)
        with self.assertRaises(ValueError):
            read_textures(data, 128)

    def test_texture_dimensions(self):
        data = resource_fixture()
        struct.pack_into('<H', data, 148, 65535)
        with self.assertRaises(ValueError):
            read_textures(data, 128)

    def test_depth_order_independent(self):
        vertices = [(-1,-1,0), (1,-1,0), (0,1,0), (-1,-1,1), (1,-1,1), (0,1,1)]
        uv = [(0,0)]*3
        faces = [((0,1,2), uv, 0), ((3,4,5), uv, 1)]
        textures = [np.full((2,2,3), (255,0,0), dtype=np.uint8),
                    np.full((2,2,3), (0,255,0), dtype=np.uint8)]
        with tempfile.TemporaryDirectory() as tmp:
            a, b = Path(tmp)/'a.png', Path(tmp)/'b.png'
            render(vertices, faces, textures, a, 0, 0, 100)
            render(vertices, list(reversed(faces)), textures, b, 0, 0, 100)
            with Image.open(a) as ia, Image.open(b) as ib:
                self.assertEqual(ia.tobytes(), ib.tobytes())
                self.assertEqual(ia.getpixel((50,50)), (0,255,0))
