"""Partial 3DX geometry reader derived from the supplied executable's loader.

Returns local-space geometry and initial transforms, with a separate embedded
texture reader. Shared meshes and engine effects are not interpreted. See docs/3DX.md for evidence.
"""
import math
import struct


def read_meshes(data):
    if len(data) < 128:
        raise ValueError('truncated 3DX header')
    def u16(offset):
        return struct.unpack_from('<H', data, offset)[0]
    def u32(offset):
        return struct.unpack_from('<I', data, offset)[0]
    cursor = 128
    def take(size):
        nonlocal cursor
        if size < 0 or size > len(data) - cursor:
            raise ValueError(f'block outside file at {cursor}: {size} bytes')
        start = cursor
        cursor += size
        return start

    take(u16(0x16) * 152)
    groups = take(u16(0x24) * 16)
    for i in range(u16(0x24)):
        group = groups + i * 16
        count = u16(group)
        records = take(count * 28)
        for j in range(count):
            take(data[records + j * 28 + 18] * 4)
            if u16(group + 8) & 1:
                take(280)
    if u32(0x54):
        grid = take(32)
        take(u32(grid + 16) * u32(grid + 20) * u32(grid + 24) * 4)
    count = u16(2)
    objects = take(count * 248)
    meshes = []
    for i in range(count):
        obj = objects + i * 248
        name = data[obj:obj + 16].split(b'\0', 1)[0].decode('latin1')
        mesh = {'index': i, 'name': name, 'object_offset': obj,
                'shared': bool(u32(obj + 0xd8)),
                'position': struct.unpack_from('<3f', data, obj + 0x10),
                'matrix': struct.unpack_from('<9f', data, obj + 0x30)}
        if any(not math.isfinite(x) for x in mesh['position'] + mesh['matrix']):
            raise ValueError('non-finite object transform')
        if not mesh['shared']:
            header = take(40)
            mesh.update(vertex_count=u32(header), triangle_count=u32(header + 4),
                        quad_count=u32(header + 8))
        meshes.append(mesh)
    owned = [m for m in meshes if not m['shared']]
    for mesh in owned:
        start = take(mesh['vertex_count'] * 12)
        mesh['vertices'] = list(struct.iter_unpack('<3f', data[start:cursor]))
        if any(not math.isfinite(x) for v in mesh['vertices'] for x in v):
            raise ValueError('non-finite vertex coordinate')
    for key, count_key, stride, fmt in [('triangles', 'triangle_count', 55, '<3H'),
                                         ('quads', 'quad_count', 68, '<4H')]:
        for mesh in owned:
            start = take(mesh[count_key] * stride)
            faces = [struct.unpack_from(fmt, data, start + i * stride)
                     for i in range(mesh[count_key])]
            if any(index >= mesh['vertex_count'] for face in faces for index in face):
                raise ValueError('polygon index outside vertex array')
            mesh[key] = faces
            uv_offset, texture_offset = (15, 39) if stride == 55 else (20, 52)
            mesh[key + '_uv'] = [list(struct.iter_unpack('<2f',
                data[start + i * stride + uv_offset:start + i * stride + texture_offset]))
                for i in range(mesh[count_key])]
            mesh[key + '_materials'] = [struct.unpack_from('<h', data, start + i * stride + texture_offset)[0]
                for i in range(mesh[count_key])]
            if any(not math.isfinite(x) for face in mesh[key + '_uv'] for uv in face for x in uv):
                raise ValueError('non-finite polygon UV')
    if sum(m['vertex_count'] for m in owned) != u32(4):
        raise ValueError('aggregate vertex count mismatch')
    if sum(m['triangle_count'] for m in owned) != u32(8):
        raise ValueError('aggregate triangle count mismatch')
    if sum(m['quad_count'] for m in owned) != u32(12):
        raise ValueError('aggregate quad count mismatch')
    return {'meshes': meshes, 'geometry_end': cursor,
            'unparsed_tail_bytes': len(data) - cursor}


def world_vertices(mesh):
    """Initial object pose, row-vector convention; no animation updates."""
    matrix, position = mesh['matrix'], mesh['position']
    return [tuple(position[j] + sum(v[k] * matrix[k * 3 + j] for k in range(3))
                  for j in range(3)) for v in mesh['vertices']]


def read_textures(data, geometry_end):
    """Follow trailing loader blocks; return bounded embedded texture payloads."""
    def u16(offset):
        return struct.unpack_from('<H', data, offset)[0]
    def u32(offset):
        return struct.unpack_from('<I', data, offset)[0]
    if len(data) < 128 or not 128 <= geometry_end <= len(data):
        raise ValueError('invalid geometry boundary')
    cursor = geometry_end
    def take(size):
        nonlocal cursor
        if size < 0 or size > len(data) - cursor:
            raise ValueError('resource block outside file')
        start = cursor
        cursor += size
        return start
    take(u32(0x28))
    take(u32(0x2c))
    count = u16(0x14)
    triggers = take(count * 68)
    for i in range(count):
        record = triggers + i * 68
        flags = u16(record + 42)
        if flags & 0x40 or flags & 0x2000 or not flags & 0x2bf:
            continue
        if flags & 0x20 and u32(record + 36):
            take(152)
        if flags & 0x200 and u32(record + 60):
            take(u32(record + 60))
    take(u16(0x18) * 64)
    take(u16(0x1a) * 16)
    if u16(0x1c):
        take(u16(0x1c) * 80 + u16(0x1e) * 48)
    if u32(0x68):
        take(16)
    texture_count = u16(0x10)
    descriptors = take(texture_count * 56)
    textures = []
    for i in range(texture_count):
        start = descriptors + i * 56
        kind = data[start + 54]
        external = kind in (1, 17, 21, 25)
        external_data = b''
        if external:
            size = u32(start + 48)
            block = take(size)
            external_data = data[block:block + size]
        width, height, bits = struct.unpack_from('<3H', data, start + 20)
        textures.append({'name': data[start:start + 20].split(b'\0', 1)[0].decode('latin1'),
                         'width': width, 'height': height, 'bits': bits,
                         'properties': u16(start + 30),
                         'palette': struct.unpack_from('<h', data, start + 34)[0],
                         'external': external, 'kind': kind, 'external_data': external_data})
    palettes_count = u16(0x12) + u16(0x20)
    take(palettes_count * 8)
    palettes = [data[(start := take(768)):start + 768] for _ in range(palettes_count)]
    pixels_start = take(u32(0x30))
    pixel_cursor = pixels_start
    for texture in textures:
        if texture['external']:
            continue
        if texture['bits'] not in (4, 8, 16):
            raise ValueError('unsupported texture bit depth')
        count = texture['width'] * texture['height']
        size = count * texture['bits'] // 8
        if pixel_cursor + size > cursor:
            raise ValueError('texture exceeds pixel block')
        texture['pixels'] = data[pixel_cursor:pixel_cursor + size]
        pixel_cursor += size
        if texture['bits'] == 8 and not 0 <= texture['palette'] < len(palettes):
            raise ValueError('texture palette out of bounds')
    if pixel_cursor != cursor or cursor != len(data):
        raise ValueError('unconsumed resource bytes')
    return {'textures': textures, 'palettes': palettes, 'end': cursor}
