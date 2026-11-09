"""Compose AI visibility with real initial-pose scene rays on local 3DX assets."""
import argparse,ctypes as c,json,struct
from pathlib import Path
from native_assets import NativeAssets,Mesh,Texture,View
from check_collision_move import Move
from check_collision_polygons import Polygon
from check_scene_movement import Config
from check_scene_object_faces import Workspace
from check_scene_faces_integration import workspace
from check_ai_search import Actor,Services,Ray,Angle,Blocked

def check(root,library):
    lib=NativeAssets(library).lib;vector=c.c_float*3;vp=c.POINTER(View)
    lib.messiah_3dx_collision_prepare.argtypes=[vp,c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    lib.messiah_3dx_collision_tree.argtypes=[vp,c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    lib.messiah_scene_move.argtypes=[vp,c.POINTER(Config),c.POINTER(Workspace),c.POINTER(Workspace),c.POINTER(Move)]
    lib.messiah_scene_sight_ray.argtypes=lib.messiah_scene_move.argtypes[:-1]+[c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(Move),c.POINTER(c.c_int)]
    lib.messiah_ai_visibility.argtypes=[c.POINTER(Actor),c.POINTER(Actor),c.POINTER(Services),c.POINTER(c.c_int)]
    stats=dict(files=0,rays=0,blocked=0,clear=0,visibility=0,filter_differences=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        maximum=1
        for ordinal in range(nm+1):
            ptr=c.c_void_p();length=c.c_size_t()
            assert not lib.messiah_3dx_collision_tree(c.byref(view),ordinal,c.byref(ptr),c.byref(length))
            maximum=max(maximum,struct.unpack('<I',c.string_at(ptr,4))[0])
        a,b=workspace(maximum),workspace(maximum);config=Config(77,0,0,0,1,maximum,maximum,maximum)
        @Ray
        def ray(ctx,scene,kind,start,end,blocked):
            if scene!=77:return -1 # Global/missing scene must not be assumed clear.
            config.kind=kind;result=Move()
            return lib.messiah_scene_sight_ray(c.byref(view),c.byref(config),c.byref(a),c.byref(b),start,end,c.byref(result),blocked)
        services=Services(None,Angle(),Blocked(),ray)
        valid=[i for i,m in enumerate(meshes) if m.triangles+m.quads]
        for i in sorted({valid[0],valid[-1]} if valid else set()):
            polygon=Polygon();assert not lib.messiah_3dx_collision_prepare(c.byref(view),i,0,c.byref(polygon))
            center=[sum(v[k] for v in polygon.vertices[:polygon.corners])/polygon.corners for k in range(3)]
            for sign in (0,1,-1):
                start=vector(*(center[k]+sign*3*polygon.normal[k] for k in range(3)))
                end=vector(*(center[k]-sign*3*polygon.normal[k] for k in range(3)))
                hits=[]
                for kind in (0,1):
                    config.kind=kind;actual=Move();blocked=c.c_int(99)
                    assert not lib.messiah_scene_sight_ray(c.byref(view),c.byref(config),c.byref(a),c.byref(b),start,end,c.byref(actual),c.byref(blocked)),path.name
                    expected=Move();expected.sweep.start=start;expected.sweep.end=end
                    assert not lib.messiah_scene_move(c.byref(view),c.byref(config),c.byref(a),c.byref(b),c.byref(expected))
                    assert bytes(actual)==bytes(expected) and blocked.value==bool(expected.flags)
                    if not sign:assert not blocked.value and not actual.queries
                    hits.append(blocked.value);stats['rays']+=1;stats['blocked']+=blocked.value;stats['clear']+=not blocked.value
                    # Invalid mode must preserve BOTH outputs after a successful query.
                    before=bytes(actual);old=blocked.value;config.mode=1
                    assert lib.messiah_scene_sight_ray(c.byref(view),c.byref(config),c.byref(a),c.byref(b),start,end,c.byref(actual),c.byref(blocked))==-1
                    assert bytes(actual)==before and blocked.value==old;config.mode=0
                stats['filter_differences']+=hits[0]!=hits[1]
                own=Actor();target=Actor();own.scene=target.scene=77
                own.position=start;target.position=end
                output=c.c_int(99)
                assert not lib.messiah_ai_visibility(c.byref(own),c.byref(target),c.byref(services),c.byref(output))
                assert output.value==hits[1]
                # Also exercise actual selected-bone endpoints, distinct positions.
                own.has_sight_point=target.has_sight_point=1;own.sight_bone=target.sight_bone=1
                own.sight_point=start;target.sight_point=end;own.position=vector();target.position=vector()
                assert not lib.messiah_ai_visibility(c.byref(own),c.byref(target),c.byref(services),c.byref(output))
                assert output.value==hits[1]
                target.scene=78;output.value=99
                assert lib.messiah_ai_visibility(c.byref(own),c.byref(target),c.byref(services),c.byref(output))==-1 and output.value==99
                stats['visibility']+=2
        stats['files']+=1
    assert stats['blocked'] and stats['clear'] and stats['visibility']
    return dict(result='PASS',**stats,scope='Real native AI endpoint selection plus serialized initial-scene collision; ray wrapper compared to native movement, not original end-to-end collision. Diagnostic points, no live actor world/global traversal/dynamic poses.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
