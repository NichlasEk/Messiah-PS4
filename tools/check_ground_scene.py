"""Exercise ground-check scene composition on local 3DX data, not full actor ticks."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets, Mesh, Texture, View
from check_collision_move import Move
from check_collision_polygons import Polygon
from check_scene_movement import Config
from check_scene_object_faces import Workspace
from check_scene_faces_integration import workspace

class State(c.Structure):
    _fields_=[('angle',c.c_int16),('face_angle',c.c_int16),('material_flags',c.c_uint32),('valid',c.c_uint32)]

def check(root,library):
    lib=NativeAssets(library).lib
    vector=c.c_float*3
    vp=c.POINTER(View)
    lib.messiah_3dx_collision_prepare.argtypes=[vp,c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    lib.messiah_3dx_collision_tree.argtypes=[vp,c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    lib.messiah_scene_move.argtypes=[vp,c.POINTER(Config),c.POINTER(Workspace),c.POINTER(Workspace),c.POINTER(Move)]
    lib.messiah_scene_ground_check.argtypes=lib.messiah_scene_move.argtypes[:-1]+[c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_uint16,c.POINTER(Move),c.POINTER(State)]
    lib.messiah_collision_query.argtypes=[c.POINTER(State),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    stats=dict(files=0,checks=0,contacts=0,misses=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes()
        nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        maximum=1
        for ordinal in range(nm+1):
            ptr=c.c_void_p();length=c.c_size_t()
            assert not lib.messiah_3dx_collision_tree(c.byref(view),ordinal,c.byref(ptr),c.byref(length))
            maximum=max(maximum,struct.unpack('<I',c.string_at(ptr,4))[0])
        a,b=workspace(maximum),workspace(maximum)
        config=Config(77,3,0,1,1,maximum,maximum,maximum)
        # Header point plus a diagnostic offset; not an authenticated actor pose.
        points=[struct.unpack_from('<3f',data,112)]
        for i,m in enumerate(meshes):
            for leaf in range(m.triangles+m.quads):
                p=Polygon()
                assert not lib.messiah_3dx_collision_prepare(c.byref(view),i,leaf,c.byref(p))
                if p.normal[1]>.75:
                    points.append(tuple(sum(v[k] for v in p.vertices[:p.corners])/p.corners for k in range(3)))
                    break
            if len(points)==2:break
        for point in points:
            base=vector(*point);offset=vector(0,3,0)
            actual=Move();state=State(17,-9,0xdeadbeef,3)
            assert not lib.messiah_scene_ground_check(c.byref(view),c.byref(config),c.byref(a),c.byref(b),base,offset,1,c.byref(actual),c.byref(state)),path.name
            reference=Move()
            reference.sweep.start=vector(*(base[k]+offset[k] for k in range(3)))
            reference.sweep.end=vector(reference.sweep.start[0],reference.sweep.start[1]-20,reference.sweep.start[2])
            reference.sweep.radius=1
            assert not lib.messiah_scene_move(c.byref(view),c.byref(config),c.byref(a),c.byref(b),c.byref(reference))
            assert bytes(actual)==bytes(reference)
            assert state.angle==17 and state.face_angle==-9 and state.valid==7
            assert state.material_flags==reference.material_flags
            value=c.c_int32()
            assert not lib.messiah_collision_query(c.byref(state),26,8192,c.byref(value))
            assert value.value==reference.material_flags&8192
            stats['checks']+=1;stats['contacts']+=actual.contacts;stats['misses']+=not actual.contacts
        stats['files']+=1
    assert stats['contacts'] and stats['misses']
    return dict(result='PASS',**stats,scope='Native ground-check composition vs direct native scene movement on serialized poses; diagnostic coordinates, not original actor tick/animation/ground response.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
