#!/usr/bin/env python3
"""Audit every 3DX file in a directory; emit metadata, never geometry."""
import argparse
import hashlib
import json
from mesh3dx import read_meshes, read_textures, world_vertices
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('directory', type=Path)
args = parser.parse_args()
paths = sorted(p for p in args.directory.rglob('*') if p.suffix.lower() == '.3dx' and p.is_file())
if not paths:
    parser.error('no 3DX files found')
rows = []
for path in paths:
    row = {'file': path.relative_to(args.directory).as_posix()}
    try:
        data = path.read_bytes()
        row['sha256'] = hashlib.sha256(data).hexdigest()
        result = read_meshes(data)
        resources = read_textures(data, result['geometry_end'])
        row['textures'] = len(resources['textures'])
        row['external_textures'] = sum(t['external'] for t in resources['textures'])
        row['resource_end'] = resources['end']
        owned = [m for m in result['meshes'] if not m['shared']]
        for mesh in owned:
            for key in ['triangles', 'quads']:
                if any(not 0 <= i < row['textures'] for i in mesh[key + '_materials']):
                    raise ValueError('material index out of bounds')
        row.update(objects=len(result['meshes']), shared=len(result['meshes'])-len(owned),
                   geometry_end=result['geometry_end'], unparsed_tail_bytes=result['unparsed_tail_bytes'])
        for key in ['vertex_count', 'triangle_count', 'quad_count']:
            row[key] = sum(m[key] for m in owned)
    except (OSError, ValueError) as error:
        row['error'] = str(error)
    rows.append(row)
print(json.dumps(rows, indent=2))
raise SystemExit(any('error' in row for row in rows))
