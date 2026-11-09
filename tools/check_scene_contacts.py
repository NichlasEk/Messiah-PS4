"""Compare combined scene queries against independent tree/filter composition."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from native_assets import NativeAssets,Mesh,Texture,View
from check_collision_polygons import Polygon
from check_collision_face import Sweep,Face
from check_collision_polygon_contact import Association
from check_scene_faces_integration import workspace
from check_scene_object_faces import Workspace

class Query(c.Structure):
    _fields_=[('center',c.c_float*3),('radius',c.c_float),('response_scale',c.c_float),('owner',c.c_uint32),('kind',c.c_int32),('mode',c.c_uint8)]


def leaves(tree,center,radius):
    pending=[0] if struct.unpack_from('<I',tree)[0] else [];result=[]
    while pending:
        i=pending.pop();x,y,z,r,left,right=struct.unpack_from('<4fII',tree,4+i*24)
        if (r+radius)**2<=(center[2]-z)**2+(center[1]-y)**2+(center[0]-x)**2:continue
        if left:pending.extend((right,left))
        else:result.append(right&65535)
    return result


def check(root,library,edge_targets=True):
    native=NativeAssets(library).lib;vector=c.c_float*3;vp=c.POINTER(View);fp=c.POINTER(c.c_float)
    native.messiah_3dx_collision_prepare.argtypes=[vp,c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_tree.argtypes=[vp,c.c_uint32,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t)]
    native.messiah_3dx_collision_local_sphere.argtypes=[vp,c.c_uint32,fp,c.c_float,fp,fp]
    native.messiah_scene_contacts.argtypes=[vp,c.POINTER(Query),c.POINTER(Workspace),c.POINTER(Workspace),c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Sweep),c.POINTER(Face),c.POINTER(Association)]
    native.messiah_collision_polygon_contact.argtypes=[c.POINTER(Sweep),c.POINTER(Face),c.POINTER(Association),c.POINTER(Association),c.c_int,c.c_uint8,c.POINTER(c.c_uint8),c.POINTER(vector),c.c_uint,fp,fp,c.c_float,c.c_float]
    stats=dict(files=0,queries=0,hits=0,boundary_final=0,polygons=0)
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
        maximum=max(struct.unpack_from('<I',t)[0] for t in trees);a=workspace(maximum);b=workspace(maximum)
        valid=[i for i,m in enumerate(meshes) if m.triangles+m.quads]
        for i in sorted({valid[0],valid[-1]} if valid else set()):
            p=Polygon()
            if native.messiah_3dx_collision_prepare(c.byref(view),i,0,c.byref(p)):raise ValueError('Prepare failed')
            center=vector(*(sum(v[j] for v in p.vertices[:p.corners])/p.corners for j in range(3)))
            # Aim near the first edge, not only at face interiors.
            edge=[p.vertices[1][j]-p.vertices[0][j] for j in range(3)]
            side=[edge[(j+1)%3]*p.normal[(j+2)%3]-edge[(j+2)%3]*p.normal[(j+1)%3] for j in range(3)]
            side_length=sum(x*x for x in side)**.5
            if edge_targets and side_length:
                center=vector(*((p.vertices[0][j]+p.vertices[1][j])/2+.125*side[j]/side_length for j in range(3)))
            start=vector(*(center[j]+3*p.normal[j] for j in range(3)));end=vector(*(center[j]-3*p.normal[j] for j in range(3)))
            delta=[end[j]-start[j] for j in range(3)];scale=sum(x*x for x in delta)**.5
            if not scale:continue
            direction=vector(*(x/scale for x in delta))
            for radius in (4.,c.c_float(3.4e38).value):
                for mode in (0,1):
                    q=Query(center,radius,scale,77,0,mode)
                    actual=Sweep(start,end,direction,.25,scale,0,1,9,vector(7,8,9));expected=Sweep.from_buffer_copy(actual)
                    face=Face();reference=Face();association=Association(7,8,9);refassoc=Association(7,8,9);hit=0
                    objects=leaves(trees[0],center,radius)
                    for mesh in reversed(objects):
                        m=meshes[mesh];flags=struct.unpack_from('<I',data,m.object_offset+204)[0]
                        if flags&0x4200:continue
                        local=vector();r=c.c_float()
                        if native.messiah_3dx_collision_local_sphere(c.byref(view),mesh,center,radius,local,c.byref(r)):raise ValueError('Local sphere failed')
                        for leaf in leaves(trees[mesh+1],local,r.value):
                            p=Polygon()
                            if native.messiah_3dx_collision_prepare(c.byref(view),mesh,leaf,c.byref(p)):raise ValueError('Prepare failed')
                            if textures[p.material].properties&2 and mode==0:continue
                            if p.corners==4:metadata=data[m.quad_offset+(leaf-m.triangles)*68:][:68]
                            else:
                                record=data[m.triangle_offset+leaf*55:][:55]
                                metadata=record[:6]+b'\xff\xff'+bytes(48)+record[43:55]
                            meta=(c.c_uint8*68).from_buffer_copy(metadata)
                            tokens=Association(p.material+1,mesh+1,q.owner)
                            special=struct.unpack_from('<I',data,m.object_offset+228)[0]!=0
                            result=native.messiah_collision_polygon_contact(c.byref(expected),c.byref(reference),c.byref(refassoc),c.byref(tokens),special,mode,meta,p.vertices,p.corners,p.normal,q.center,q.radius,q.response_scale)
                            if result<0:raise ValueError('Reference polygon failed')
                            hit|=result;stats['polygons']+=1
                    result=native.messiah_scene_contacts(c.byref(view),c.byref(q),c.byref(a),c.byref(b),maximum,len(objects),maximum,c.byref(actual),c.byref(face),c.byref(association))
                    if result!=hit or bytes(actual)!=bytes(expected) or bytes(face)!=bytes(reference) or bytes(association)!=bytes(refassoc):raise ValueError(f'Scene contact mismatch {path.name}/{i}/{radius}/{mode}')
                    stats['queries']+=1;stats['hits']+=hit;stats['boundary_final']+=bool(hit and actual.response_marker)
        stats['files']+=1
    if not stats['queries']:raise ValueError('No queries')
    return dict(result='PASS',**stats,scope='Independent serialized scene/object traversal, material filter and metadata assembly with verified native polygon caller. Initial poses/materials only; not original full response.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path);p.add_argument('--interiors',action='store_true')
    a=p.parse_args();print(json.dumps(check(a.root,a.library,not a.interiors),indent=2))
