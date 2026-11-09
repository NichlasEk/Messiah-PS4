"""Exercise initial-scene movement and independently check its query adapter."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets,Mesh,Texture,View
from check_collision_polygons import Polygon
from check_collision_face import Sweep,Face
from check_collision_polygon_contact import Association
from check_collision_move import Move,Callback
from check_collision_response import Motion
from check_scene_contacts import Query
from check_scene_object_faces import Workspace
from check_scene_faces_integration import workspace

class Config(c.Structure):
    _fields_=[('owner',c.c_uint32),('owner_flags',c.c_uint16),('kind',c.c_int32),('mode',c.c_uint8),
              ('iterations',c.c_uint),('node_budget',c.c_size_t),('object_budget',c.c_size_t),('face_budget',c.c_size_t)]


def check(root,library,point=False,auxiliary=False):
    native=NativeAssets(library).lib;vector=c.c_float*3;vp=c.POINTER(View)
    native.messiah_3dx_collision_prepare.argtypes=[vp,c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_tree.argtypes=[vp,c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    native.messiah_scene_contacts.argtypes=[vp,c.POINTER(Query),c.POINTER(Workspace),c.POINTER(Workspace),c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Sweep),c.POINTER(Face),c.POINTER(Association)]
    native.messiah_scene_move.argtypes=[vp,c.POINTER(Config),c.POINTER(Workspace),c.POINTER(Workspace),c.POINTER(Move)]
    native.messiah_collision_move.argtypes=[c.POINTER(Move),c.c_uint,Callback,c.c_void_p]
    scene_fn=native.messiah_scene_move_motion if auxiliary else native.messiah_scene_move
    move_fn=native.messiah_collision_move_motion if auxiliary else native.messiah_collision_move
    scene_fn.argtypes=native.messiah_scene_move.argtypes+([c.POINTER(Motion)] if auxiliary else [])
    move_fn.argtypes=native.messiah_collision_move.argtypes+([c.POINTER(Motion)] if auxiliary else [])
    from check_sight_scene import Scene
    native.messiah_world_move.argtypes=[c.POINTER(Scene),c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Config),c.POINTER(Workspace),c.POINTER(Workspace),c.POINTER(Move)]
    stats=dict(files=0,motions=0,queries=0,contacts=0,adjusted_positions=0,world_motions=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):raise ValueError('Open failed')
        maximum=0
        for ordinal in range(nm+1):
            ptr=c.c_void_p();length=c.c_size_t()
            if native.messiah_3dx_collision_tree(c.byref(view),ordinal,c.byref(ptr),c.byref(length)):raise ValueError('Missing tree')
            maximum=max(maximum,struct.unpack('<I',c.string_at(ptr,4))[0])
        a,b=workspace(maximum),workspace(maximum);config=Config(77,3,0,0 if point else 1,3,maximum,maximum,maximum)
        @Callback
        def reference(context,center,radius,sweep,face,association,mask):
            q=Query(vector(*center[:3]),radius,sweep.contents.scale,77,0,config.mode)
            status=native.messiah_scene_contacts(c.byref(view),c.byref(q),c.byref(a),c.byref(b),maximum,maximum,maximum,sweep,face,association)
            if status==1:
                assoc=association.contents
                special=struct.unpack_from('<I',data,meshes[assoc.object-1].object_offset+228)[0]!=0
                mask[0]=0x30000|textures[assoc.material-1].properties|(0x400 if special else 0)
            return status
        valid=[i for i,m in enumerate(meshes) if m.triangles+m.quads]
        for i in sorted({valid[0],valid[-1]} if valid else set()):
            p=Polygon()
            if native.messiah_3dx_collision_prepare(c.byref(view),i,0,c.byref(p)):raise ValueError('Prepare failed')
            center=[sum(v[j] for v in p.vertices[:p.corners])/p.corners for j in range(3)]
            for sign in (1,-1):
                start=vector(*(center[j]+3*sign*p.normal[j] for j in range(3)))
                end=vector(*(center[j]-3*sign*p.normal[j] for j in range(3)))
                actual=Move();actual.sweep=Sweep(start,end,vector(),0 if point else .25,0,0,0,9,vector(7,8,9))
                initial=Move.from_buffer_copy(actual)
                expected=Move.from_buffer_copy(actual)
                motion=Motion(vector(7,8,9),0 if sign==1 else 2,(c.c_double*3)(7,8,9))
                expected_motion=Motion.from_buffer_copy(motion)
                r=scene_fn(c.byref(view),c.byref(config),c.byref(a),c.byref(b),c.byref(actual),*([c.byref(motion)] if auxiliary else []))
                s=move_fn(c.byref(expected),3,reference,None,*([c.byref(expected_motion)] if auxiliary else []))
                if auxiliary and bytes(motion)!=bytes(expected_motion):raise ValueError("Auxiliary mismatch")
                if r or s or bytes(actual)!=bytes(expected):raise ValueError(f'Movement mismatch/failure {path.name}/{i}/{sign}: {r}/{s}')
                if not auxiliary:
                    # Repeated scene geometry must not double collision response.
                    # One disabled entry also exercises registry ordering/skips.
                    scenes=(Scene*3)(Scene(c.pointer(view),76,3,0,1),Scene(c.pointer(view),77,3,1,1),Scene(c.pointer(view),78,3,1,1))
                    whole=Move.from_buffer_copy(initial)
                    assert not native.messiah_world_move(scenes,3,c.c_size_t(-1).value,15,c.byref(config),c.byref(a),c.byref(b),c.byref(whole))
                    for field in ('position','flags','material_flags','queries','contacts'):
                        left,right=getattr(whole,field),getattr(actual,field)
                        assert (bytes(left)==bytes(right) if field=='position' else left==right),(path.name,field)
                    stats['world_motions']+=1
                stats['motions']+=1;stats['queries']+=actual.queries;stats['contacts']+=actual.contacts
                stats['adjusted_positions']+=bytes(actual.position)!=bytes(end)
        stats['files']+=1
    if not stats['motions']:raise ValueError('No movements')
    return dict(result='PASS',**stats,point=point,auxiliary=auxiliary,scope='Native initial-scene movement vs independently wired contact/material callback on the verified generic loop. Also checks three-entry registries with duplicate geometry and disabled scenes against single-scene sphere/point response. Not full original actor/gameplay comparison.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    p.add_argument('--point',action='store_true');p.add_argument('--auxiliary',action='store_true')
    a=p.parse_args();print(json.dumps(check(a.root,a.library,a.point,a.auxiliary),indent=2))
