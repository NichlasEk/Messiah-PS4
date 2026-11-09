#!/usr/bin/env python3
"""Compare native 3DX geometry/resources with the independent Python reader."""
import argparse
import json
from pathlib import Path
from mesh3dx import read_meshes, read_textures, world_vertices
from native_assets import NativeAssets


def check(library, directory):
    native=NativeAssets(library);rows=[]
    for path in sorted(directory.iterdir()):
        if path.suffix.casefold()!='.3dx':continue
        data=path.read_bytes()
        expected=read_meshes(data);resources=read_textures(data,expected['geometry_end'])
        actual,nresources=native.read_set(data)
        if actual['geometry_end']!=expected['geometry_end'] or nresources!=resources:
            raise ValueError(f'resource/boundary mismatch: {path.name}')
        if len(actual['meshes'])!=len(expected['meshes']):raise ValueError(f'mesh count mismatch: {path.name}')
        for a,b in zip(actual['meshes'],expected['meshes']):
            for key in ['index','name','shared','position','matrix','vertex_count','triangle_count','quad_count',
                        'vertices','triangles','quads','triangles_uv','quads_uv','triangles_materials','quads_materials']:
                if a[key]!=b[key]:raise ValueError(f'mismatch: {path.name}, mesh {a["index"]}, {key}')
            if a['native_world_vertices']!=world_vertices(b):raise ValueError(f'world transform mismatch: {path.name}')
        rows.append({'file':path.name,'meshes':len(actual['meshes']),
                     'vertices':sum(m['vertex_count'] for m in actual['meshes']),
                     'polygons':sum(m['triangle_count']+m['quad_count'] for m in actual['meshes']),
                     'textures':len(resources['textures']),'identical':True})
    if not rows:raise ValueError('no 3DX files')
    return {'files':len(rows),'results':rows}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path);parser.add_argument('directory',type=Path)
    args=parser.parse_args()
    print(json.dumps(check(args.library,args.directory),indent=2))
