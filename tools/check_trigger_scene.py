"""Exercise owned trigger/animation scene loading across the local3DX corpus."""
import argparse,ctypes as c,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
from check_3dx_triggers import Trigger
from check_trigger_contact import Contact
from check_trigger_pass import Node
from check_trigger_activation import Animation,Link
from check_object_animations import Animation as Resource
from check_trigger_camera_nearest import Point
class Scene(c.Structure):
    _fields_=[('source',View)]+[(n,c.c_size_t) for n in ('count','mesh_count','camera_count','bytes')]+[('nodes',c.POINTER(Node)),('contacts',c.POINTER(Contact)),('records',c.POINTER(Trigger)),('links',c.POINTER(Link)),('animations',c.POINTER(Animation)),('resources',c.POINTER(Resource)),('present',c.POINTER(c.c_uint8)),('cameras',c.POINTER(Point))]
def check(root,library):
    lib=NativeAssets(library).lib;create=lib.messiah_trigger_scene_create;destroy=lib.messiah_trigger_scene_destroy
    create.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(c.POINTER(Scene))];destroy.argtypes=[c.POINTER(Scene)]
    stats=dict(files=0,triggers=0,animations=0,cameras=0,peak_bytes=0)
    absent=c.c_size_t(-1).value
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        pointer=c.POINTER(Scene)();status=create(c.byref(view),1000000,64*1024*1024,c.byref(pointer));assert not status,(path.name,status)
        try:
            s=pointer.contents;assert s.mesh_count==nm and s.count==struct.unpack_from('<H',data,20)[0] and s.camera_count==struct.unpack_from('<H',data,26)[0]
            for i in range(nm):
                assert bool(s.present[i])==bool(struct.unpack_from('<I',data,meshes[i].object_offset+228)[0])
                if s.present[i]:
                    r=s.resources[i];a=s.animations[i];assert (a.state,a.mode,a.frame)==(r.state,r.mode,r.frame)
                    stats['animations']+=1
            for i in range(s.count):
                r=s.records[i];n=s.nodes[i];link=s.links[i]
                assert (n.state,n.flags)==struct.unpack_from('<HH',data,r.record_offset+40)
                assert n.next==r.next and bool(link.has_mesh)==(r.mesh!=absent)
                assert link.animation==(r.mesh if r.mesh!=absent and s.present[r.mesh] else absent)
            assert source.raw[:len(data)]==data
            stats['files']+=1;stats['triggers']+=s.count;stats['cameras']+=s.camera_count;stats['peak_bytes']=max(stats['peak_bytes'],s.bytes)
        finally:destroy(pointer)
    return dict(result='PASS',**stats,scope='Native owned scene construction and destruction over all assets; trigger-to-shared-animation mapping and initial fields, immutable data. Underlying loader semantics have separate original executable oracles. No trigger execution/playback/world scheduler proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.library),indent=2))
