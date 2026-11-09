"""Check composed object queries against independent serialized-tree traversal."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets,Mesh,Texture,View
from audit_collision_trees import Node
from check_collision_polygons import Polygon
from check_collision_face import Sweep,Face

class Workspace(c.Structure):
    _fields_=[('nodes',c.POINTER(Node)),('node_capacity',c.c_size_t),('stack',c.POINTER(c.c_size_t)),('stack_capacity',c.c_size_t),('candidates',c.POINTER(c.c_uint16)),('candidate_capacity',c.c_size_t)]


def check(root,library):
    native=NativeAssets(library).lib;vector=c.c_float*3
    native.messiah_3dx_collision_prepare.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_tree.argtypes=[c.POINTER(View),c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    native.messiah_scene_face.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.c_uint32,c.POINTER(Sweep),c.POINTER(Face)]
    native.messiah_scene_object_faces.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint32,c.POINTER(c.c_float),c.c_float,c.c_int32,c.c_uint8,c.POINTER(Workspace),c.c_size_t,c.c_size_t,c.POINTER(Sweep),c.POINTER(Face)]
    stats=dict(files=0,objects=0,queries=0,queries_with_hits=0,candidates=0,filtered=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):raise ValueError('Open failed')
        stats['files']+=1
        for i,mesh in enumerate(meshes):
            pointer=c.c_void_p();length=c.c_size_t()
            if native.messiah_3dx_collision_tree(c.byref(view),i+1,c.byref(pointer),c.byref(length)):raise ValueError('Missing tree')
            tree=c.string_at(pointer,length.value);n=struct.unpack_from('<I',tree)[0]
            nodes=(Node*n)();stack=(c.c_size_t*n)();candidates=(c.c_uint16*n)();work=Workspace(nodes,n,stack,n,candidates,n)
            if not mesh.triangles+mesh.quads:continue
            p=Polygon()
            if native.messiah_3dx_collision_prepare(c.byref(view),i,0,c.byref(p)):raise ValueError('Prepare failed')
            # Local center from the first source polygon, independent of tree decoder.
            record=mesh.triangle_offset if mesh.triangles else mesh.quad_offset
            ids=struct.unpack_from('<'+'H'*p.corners,data,record)
            local_vertices=[struct.unpack_from('<3f',data,mesh.vertex_offset+v*12) for v in ids]
            center=vector(*(sum(v[j] for v in local_vertices)/p.corners for j in range(3)))
            world=[sum(v[j] for v in p.vertices[:p.corners])/p.corners for j in range(3)]
            start=vector(*(world[j]+3*p.normal[j] for j in range(3)));end=vector(*(world[j]-3*p.normal[j] for j in range(3)))
            direction=vector(*(end[j]-start[j] for j in range(3)))
            for radius in (4.,c.c_float(3.4e38).value):
                initial=Sweep(start,end,direction,.25,1,0,1,9,vector(7,8,9))
                actual=Sweep.from_buffer_copy(initial);expected=Sweep.from_buffer_copy(initial)
                face=Face(7,11,19,(c.c_float*4)(23,29,31,37),(c.c_uint8*68)(*([0xa5]*68)));reference=Face.from_buffer_copy(face)
                # Read serialized nodes directly, not native loader/traversal.
                pending=[0] if n else [];leaves=[]
                while pending:
                    index=pending.pop();x,y,z,r,left,right=struct.unpack_from('<4fII',tree,4+index*24)
                    distance=(center[2]-z)**2+(center[1]-y)**2+(center[0]-x)**2
                    if (r+radius)**2<=distance:continue
                    if left:pending.extend((right,left))
                    else:leaves.append(right&65535)
                hit=0
                for leaf in leaves:
                    quad=leaf>=mesh.triangles;index=leaf-mesh.triangles if quad else leaf
                    offset=(mesh.quad_offset if quad else mesh.triangle_offset)+index*(68 if quad else 55)
                    material=struct.unpack_from('<h',data,offset+(52 if quad else 39))[0]
                    if textures[material].properties&2:stats['filtered']+=1;continue
                    result=native.messiah_scene_face(c.byref(view),i,leaf,i+1,c.byref(expected),c.byref(reference))
                    if result<0:raise ValueError('Reference face failed')
                    hit |= result
                result=native.messiah_scene_object_faces(c.byref(view),i,i+1,center,radius,0,0,c.byref(work),n,len(leaves),c.byref(actual),c.byref(face))
                if result!=hit or bytes(actual)!=bytes(expected) or bytes(face)!=bytes(reference):raise ValueError(f'Object composition mismatch {path.name}/{i}/{radius}')
                stats['queries']+=1;stats['queries_with_hits']+=hit;stats['candidates']+=len(leaves)
            stats['objects']+=1
    if not stats['files']:raise ValueError('No scenes')
    return dict(result='PASS',**stats,scope='Native object integration vs independent serialized-tree traversal/material predicate plus verified native leaf tests. Not an end-to-end original world/actor collision comparison.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
