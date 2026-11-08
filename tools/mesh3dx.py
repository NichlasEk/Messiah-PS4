"""Partial 3DX geometry reader derived from the supplied executable's loader.

Returns local-space geometry. Shared meshes, transforms and the trailing resource
sections are intentionally not interpreted. See docs/3DX.md for evidence.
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
                'shared': bool(u32(obj + 0xd8))}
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
    if sum(m['vertex_count'] for m in owned) != u32(4):
        raise ValueError('aggregate vertex count mismatch')
    if sum(m['triangle_count'] for m in owned) != u32(8):
        raise ValueError('aggregate triangle count mismatch')
    if sum(m['quad_count'] for m in owned) != u32(12):
        raise ValueError('aggregate quad count mismatch')
    return {'meshes': meshes, 'geometry_end': cursor,
            'unparsed_tail_bytes': len(data) - cursor}
