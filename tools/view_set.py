#!/usr/bin/env python3
"""Export a 3DX set's initial pose to OBJ/MTL/PNG and a diagnostic preview.

Uses embedded 8-bit textures and a selected frame of external STM sequences.
Unresolved textures are explicit magenta placeholders. Ignores engine lighting, transparency, culling and animation.
"""
import argparse
import json
from pathlib import Path
import numpy as np
from PIL import Image
try:
    from .stm import Stm, resolve_external
    from .mesh3dx import read_meshes, read_textures, world_vertices
except ImportError:
    from stm import Stm, resolve_external
    from mesh3dx import read_meshes, read_textures, world_vertices


def render(vertices, triangles, images, path, azimuth=35, elevation=25, size=900):
    """Orthographic, two-sided, unlit diagnostic rasterizer with depth testing."""
    az, el = np.radians([azimuth, elevation])
    right = np.array([np.cos(az), 0, -np.sin(az)])
    up = np.array([np.sin(az)*np.sin(el), np.cos(el), np.cos(az)*np.sin(el)])
    forward = np.cross(right, up)
    points = np.asarray(vertices, dtype=float)
    points -= (points.min(axis=0) + points.max(axis=0)) / 2
    projected = points @ np.array([right, up, forward]).T
    projected[:, :2] -= (projected[:, :2].min(axis=0) + projected[:, :2].max(axis=0)) / 2
    span = np.ptp(projected[:, :2], axis=0).max()
    if not np.isfinite(span) or span <= 0:
        raise ValueError('empty or degenerate set bounds')
    projected[:, :2] *= (size - 60) / span
    projected[:, 0] += size / 2
    projected[:, 1] = size / 2 - projected[:, 1]
    rgb = np.full((size, size, 3), (24, 30, 40), dtype=np.uint8)
    depth = np.full((size, size), -np.inf)
    for indices, uv, material in triangles:
        p = projected[list(indices)]
        low = np.maximum(np.floor(p[:, :2].min(axis=0)).astype(int), 0)
        high = np.minimum(np.ceil(p[:, :2].max(axis=0)).astype(int), size-1)
        if np.any(low > high):
            continue
        x, y = np.meshgrid(np.arange(low[0], high[0]+1)+0.5, np.arange(low[1], high[1]+1)+0.5)
        denominator = (p[1, 1]-p[2, 1])*(p[0, 0]-p[2, 0])+(p[2, 0]-p[1, 0])*(p[0, 1]-p[2, 1])
        if abs(denominator) < 1e-10:
            continue
        a = ((p[1, 1]-p[2, 1])*(x-p[2, 0])+(p[2, 0]-p[1, 0])*(y-p[2, 1]))/denominator
        b = ((p[2, 1]-p[0, 1])*(x-p[2, 0])+(p[0, 0]-p[2, 0])*(y-p[2, 1]))/denominator
        c = 1-a-b
        z = a*p[0, 2]+b*p[1, 2]+c*p[2, 2]
        region = np.s_[low[1]:high[1]+1, low[0]:high[0]+1]
        visible = (a >= -1e-7) & (b >= -1e-7) & (c >= -1e-7) & (z > depth[region])
        if not visible.any():
            continue
        texture = images[material]
        uv = np.asarray(uv)
        u = a*uv[0, 0]+b*uv[1, 0]+c*uv[2, 0]
        v = a*uv[0, 1]+b*uv[1, 1]+c*uv[2, 1]
        tx = np.floor((u % 1)*texture.shape[1]).astype(int)
        ty = np.floor((v % 1)*texture.shape[0]).astype(int)
        rgb[region][visible] = texture[ty[visible], tx[visible]]
        depth[region][visible] = z[visible]
    with path.open('xb') as output:
        Image.fromarray(rgb).save(output, format='PNG')
    return int(np.isfinite(depth).sum())


def load_set(source, texture_frame=0, native_library=None):
    if texture_frame < 0:
        raise ValueError('negative texture frame')
    data = source.read_bytes()
    if native_library is not None:
        try:
            from .native_assets import NativeAssets
        except ImportError:
            from native_assets import NativeAssets
        model, resources = NativeAssets(native_library).read_set(data)
    else:
        model = read_meshes(data)
        resources = read_textures(data, model['geometry_end'])
    if any(m['shared'] for m in model['meshes']):
        raise ValueError('shared meshes not supported')
    images, placeholders = [], []
    model['external_textures'] = []
    for i, texture in enumerate(resources['textures']):
        if texture['external']:
            record = {'material': i}
            model['external_textures'].append(record)
            try:
                path = resolve_external(source, texture['external_data'])
                sequence = Stm(path.read_bytes())
                frame = texture_frame % sequence.count
                pixels = np.frombuffer(sequence.frame(frame), dtype=np.uint8).reshape(sequence.height, sequence.width)
                palette = np.frombuffer(sequence.palette, dtype=np.uint8).reshape(256, 3)
                images.append(palette[pixels])
                record.update(file=path.name, frames=sequence.count, selected_frame=frame)
                continue
            except (OSError, ValueError) as error:
                record['error'] = str(error)
        if texture['external'] or texture['bits'] != 8:
            images.append(np.full((8, 8, 3), (255, 0, 255), dtype=np.uint8))
            placeholders.append(i)
            continue
        if not texture['width'] or not texture['height']:
            raise ValueError('zero texture dimensions')
        palette = np.frombuffer(resources['palettes'][texture['palette']], dtype=np.uint8).reshape(256, 3)
        pixels = np.frombuffer(texture['pixels'], dtype=np.uint8).reshape(texture['height'], texture['width'])
        images.append(palette[pixels])
    vertices, triangles = [], []
    for mesh in model['meshes']:
        base = len(vertices)
        vertices.extend(mesh['native_world_vertices'] if native_library is not None else world_vertices(mesh))
        for key in ['triangles', 'quads']:
            for face, uv, material in zip(mesh[key], mesh[key+'_uv'], mesh[key+'_materials']):
                if not 0 <= material < len(images):
                    raise ValueError('material index outside texture list')
                pieces = [(0, 1, 2)] if len(face) == 3 else [(0, 1, 3), (1, 2, 3)]
                for piece in pieces:
                    triangles.append((tuple(base+face[j] for j in piece), [uv[j] for j in piece], material))
    if not vertices or not triangles:
        raise ValueError('empty set')
    return model, vertices, triangles, images, placeholders


def export(source, destination, azimuth=35, elevation=25):
    model, vertices, triangles, images, placeholders = load_set(source)
    destination.mkdir(parents=True, exist_ok=False)
    for i, pixels in enumerate(images):
        Image.fromarray(pixels).save(destination / f'texture_{i:03d}.png')
    with (destination / 'set.mtl').open('x') as out:
        for i in range(len(images)):
            out.write(f'newmtl material_{i}\nKd 1 1 1\nmap_Kd texture_{i:03d}.png\n\n')
    with (destination / 'set.obj').open('x') as out:
        out.write('# Initial pose; unlit; no engine effects\nmtllib set.mtl\n')
        for v in vertices:
            out.write('v ' + ' '.join(format(x, '.9g') for x in v) + '\n')
        for _, uv, _ in triangles:
            for u, v in uv:
                out.write(f'vt {u:.9g} {1-v:.9g}\n')
        for i, (face, _, material) in enumerate(triangles):
            out.write(f'usemtl material_{material}\nf ' + ' '.join(f'{index+1}/{i*3+j+1}' for j,index in enumerate(face)) + '\n')
    filled = render(vertices, triangles, images, destination / 'preview.png', azimuth, elevation)
    report = {'source': source.name, 'objects': len(model['meshes']), 'vertices': len(vertices),
              'triangles': len(triangles), 'textures': len(images), 'placeholder_materials': placeholders,
              'external_textures': model['external_textures'], 'rendered_pixels': filled, 'limitations': 'Initial pose, unlit, opaque, two-sided; UV orientation and colors not compared to original game.'}
    (destination / 'report.json').write_text(json.dumps(report, indent=2)+'\n')
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--azimuth', type=float, default=35)
    parser.add_argument('--elevation', type=float, default=25)
    args = parser.parse_args()
    try:
        print(json.dumps(export(args.source, args.destination, args.azimuth, args.elevation), indent=2))
    except (ValueError, OSError) as error:
        parser.error(str(error))
