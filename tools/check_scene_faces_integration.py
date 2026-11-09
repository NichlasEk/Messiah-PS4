"""Compare scene face composition with independent scene-tree dispatch."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets, Mesh, Texture, View
from audit_collision_trees import Node
from check_collision_polygons import Polygon
from check_collision_face import Sweep, Face
from check_scene_object_faces import Workspace


def workspace(n):
    return Workspace((Node*n)(),n,(c.c_size_t*n)(),n,(c.c_uint16*n)(),n)


def check(root,library):
    native=NativeAssets(library).lib; vector=c.c_float*3
    vp=c.POINTER(View); fp=c.POINTER(c.c_float); wp=c.POINTER(Workspace)
    native.messiah_3dx_collision_prepare.argtypes=[vp,c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_tree.argtypes=[vp,c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    native.messiah_3dx_collision_local_sphere.argtypes=[vp,c.c_uint32,fp,c.c_float,fp,fp]
    native.messiah_scene_object_faces.argtypes=[vp,c.c_uint32,c.c_uint32,fp,c.c_float,c.c_int32,c.c_uint8,wp,c.c_size_t,c.c_size_t,c.POINTER(Sweep),c.POINTER(Face)]
    native.messiah_scene_faces.argtypes=[vp,fp,c.c_float,c.c_int32,c.c_uint8,wp,wp,c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Sweep),c.POINTER(Face)]
    stats=dict(files=0,queries=0,hits=0,object_candidates=0,excluded_objects=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):raise ValueError('Open failed')
        trees=[]
        for ordinal in range(nm+1):
            ptr=c.c_void_p();length=c.c_size_t()
            if native.messiah_3dx_collision_tree(c.byref(view),ordinal,c.byref(ptr),c.byref(length)):raise ValueError('Missing tree')
            trees.append(c.string_at(ptr,length.value))
        counts=[struct.unpack_from('<I',t)[0] for t in trees];maximum=max(counts)
        a,b,refwork=workspace(maximum),workspace(maximum),workspace(maximum)
        valid=[i for i,m in enumerate(meshes) if m.triangles+m.quads]
        for i in sorted({valid[0],valid[-1]} if valid else set()):
            p=Polygon()
            if native.messiah_3dx_collision_prepare(c.byref(view),i,0,c.byref(p)):raise ValueError('Prepare failed')
            center=vector(*(sum(v[j] for v in p.vertices[:p.corners])/p.corners for j in range(3)))
            start=vector(*(center[j]+3*p.normal[j] for j in range(3)))
            end=vector(*(center[j]-3*p.normal[j] for j in range(3)))
            direction=vector(*(end[j]-start[j] for j in range(3)))
            for radius in (4.,c.c_float(3.4e38).value):
                actual=Sweep(start,end,direction,.25,1,0,1,9,vector(7,8,9));expected=Sweep.from_buffer_copy(actual)
                face=Face();reference=Face.from_buffer_copy(face)
                pending=[0] if counts[0] else [];leaves=[]
                while pending:
                    index=pending.pop();x,y,z,r,left,right=struct.unpack_from('<4fII',trees[0],4+index*24)
                    distance=(center[2]-z)**2+(center[1]-y)**2+(center[0]-x)**2
                    if (r+radius)**2<=distance:continue
                    if left:pending.extend((right,left))
                    else:leaves.append(right&65535)
                hit=0
                for mesh in reversed(leaves):
                    flags=struct.unpack_from('<I',data,meshes[mesh].object_offset+204)[0]
                    if flags&0x4200:stats['excluded_objects']+=1;continue
                    local=vector();r=c.c_float()
                    if native.messiah_3dx_collision_local_sphere(c.byref(view),mesh,center,radius,local,c.byref(r)):raise ValueError('Local sphere failed')
                    result=native.messiah_scene_object_faces(c.byref(view),mesh,mesh+1,local,r,0,0,c.byref(refwork),maximum,maximum,c.byref(expected),c.byref(reference))
                    if result<0:raise ValueError('Reference object failed')
                    hit|=result
                result=native.messiah_scene_faces(c.byref(view),center,radius,0,0,c.byref(a),c.byref(b),maximum,len(leaves),maximum,c.byref(actual),c.byref(face))
                if result!=hit or bytes(actual)!=bytes(expected) or bytes(face)!=bytes(reference):raise ValueError(f'Scene mismatch {path.name}/{i}/{radius}')
                stats['queries']+=1;stats['hits']+=hit;stats['object_candidates']+=len(leaves)
        stats['files']+=1
    if not stats['queries']:raise ValueError('No queries')
    return dict(result='PASS',**stats,scope='Independent serialized scene traversal/reverse dispatch/flag filter plus verified native object queries. Not full original world response.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
