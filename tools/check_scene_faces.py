"""Compare original face hits using prepared polygons from local original scenes."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets,Mesh,Texture,View
from check_collision_polygons import Polygon
from check_collision_face import Sweep,Face,compare


def scene_cases(root,library,stats):
    native=NativeAssets(library).lib
    native.messiah_3dx_collision_prepare.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_scene_face.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.c_uint32,c.POINTER(Sweep),c.POINTER(Face)]
    vector=c.c_float*3
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):raise ValueError('Open failed')
        stats['files']+=1
        for i,mesh in enumerate(meshes):
            if not mesh.triangles+mesh.quads:continue
            special=bool(struct.unpack_from('<I',data,mesh.object_offset+0xe4)[0])
            for leaf in sorted({0,mesh.triangles+mesh.quads-1}):
                p=Polygon()
                if native.messiah_3dx_collision_prepare(c.byref(view),i,leaf,c.byref(p)):raise ValueError('Prepare failed')
                metadata=bytearray(68)
                if p.corners==4:
                    offset=mesh.quad_offset+(leaf-mesh.triangles)*68;metadata[:]=data[offset:offset+68]
                else:
                    # Original triangle preparation defines indices/sentinel and
                    # local normal. Other stack bytes are unspecified. Use a
                    # deterministic fill identically for both runtimes.
                    offset=mesh.triangle_offset+leaf*55
                    metadata[:6]=data[offset:offset+6];metadata[6:8]=b'\xff\xff';metadata[56:68]=data[offset+43:offset+55]
                record=(c.c_uint8*68).from_buffer_copy(metadata)
                center=[sum(v[j] for v in p.vertices[:p.corners])/p.corners for j in range(3)]
                stats['polygons']+=1
                for reverse in (False,True):
                    start=vector(*(center[j]+3*p.normal[j] for j in range(3)))
                    end=vector(*(center[j]-3*p.normal[j] for j in range(3)))
                    if reverse:start,end=end,start
                    direction=vector(*(end[j]-start[j] for j in range(3)))
                    sweep=Sweep(start,end,direction,.25,1,0,1,0x12345678,vector(7,8,9))
                    def run_native(token,query,contact):
                        return native.messiah_scene_face(c.byref(view),i,leaf,token,c.byref(query),c.byref(contact))
                    yield p.vertices,p.normal,sweep,record,special,run_native


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path);p.add_argument('root',type=Path)
    a=p.parse_args();stats={'files':0,'polygons':0}
    result=compare(a.executable,a.library,scene_cases(a.root,a.library,stats))
    result.update(stats);result['input_scope']='First/last actual polygon of each object at serialized initial pose, forward/reverse center sweeps. Original face routines execute; original scene loader/material filtering/actor simulation do not.'
    print(json.dumps(result,indent=2))
