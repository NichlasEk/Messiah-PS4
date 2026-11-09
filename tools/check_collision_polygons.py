"""Check real 3DX collision-tree leaves against native polygon resolution."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from mesh3dx import read_meshes
from native_assets import NativeAssets, Mesh, Texture, View


class Polygon(c.Structure):
    _fields_=[('corners',c.c_uint32),('indices',c.c_uint16*4),('vertices',(c.c_float*3)*4),
              ('normal',c.c_float*3),('material',c.c_int32)]


def check(root,library):
    native=NativeAssets(library).lib
    native.messiah_3dx_collision_polygon.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_tree.argtypes=[c.POINTER(View),c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    totals=dict(files=0,object_leaves=0,scene_leaves=0,triangles=0,quads=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();expected=read_meshes(data);source=c.create_string_buffer(data);view=View()
        count=len(expected['meshes']);texture_count=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*count)();textures=(Texture*texture_count)()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,count,textures,texture_count):raise ValueError('Open failed')
        normals=[[] for _ in meshes]
        cursor=expected['geometry_end']-sum(m['triangle_count']*55+m['quad_count']*68 for m in expected['meshes'])
        for kind,stride,offset in [('triangles',55,43),('quads',68,56)]:
            for i,m in enumerate(expected['meshes']):
                for _ in m[kind]:
                    normals[i].append(struct.unpack_from('<3f',data,cursor+offset));cursor+=stride
        block_cursor=expected['geometry_end']+struct.unpack_from('<I',data,40)[0]
        for ordinal in range(count+1):
            pointer=c.c_void_p();size=c.c_size_t()
            if native.messiah_3dx_collision_tree(c.byref(view),ordinal,c.byref(pointer),c.byref(size)):raise ValueError('Tree span failure')
            n=struct.unpack_from('<I',data,block_cursor)[0];expected_size=4+n*24
            if size.value!=expected_size or c.string_at(pointer,size.value)!=data[block_cursor:block_cursor+expected_size]:raise ValueError('Tree span mismatch')
            for j in range(n):
                left,leaf=struct.unpack_from('<II',data,block_cursor+4+j*24+16)
                if left:continue
                leaf &= 65535
                if not ordinal:
                    if leaf>=count:raise ValueError('Scene leaf not an object index')
                    totals['scene_leaves']+=1;continue
                i=ordinal-1;m=expected['meshes'][i];polygon=Polygon()
                if native.messiah_3dx_collision_polygon(c.byref(view),i,leaf,c.byref(polygon)):raise ValueError(f'{path.name}: unresolved leaf {leaf}')
                quad=leaf>=m['triangle_count'];index=leaf-m['triangle_count'] if quad else leaf
                kind='quads' if quad else 'triangles';corners=4 if quad else 3
                ids=m[kind][index]
                if polygon.corners!=corners or tuple(polygon.indices[:corners])!=ids or polygon.material!=m[kind+'_materials'][index]:raise ValueError('Polygon metadata mismatch')
                if tuple(polygon.normal)!=normals[i][leaf]:raise ValueError('Stored normal mismatch')
                if [tuple(polygon.vertices[k]) for k in range(corners)]!=[m['vertices'][v] for v in ids]:raise ValueError('Local vertices mismatch')
                totals['object_leaves']+=1;totals[kind]+=1
            block_cursor+=expected_size
        totals['files']+=1
    if not totals['files']:raise ValueError('No input scenes')
    return dict(result='PASS',**totals,scope='Actual scene/object leaf mapping and local polygon inputs. No contact intersection, transforms or gameplay proof.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
