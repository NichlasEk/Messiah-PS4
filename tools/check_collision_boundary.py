"""Compare entire original polygon edge/vertex routine with native composition."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from probe_collision_edges import OriginalEdges
from check_collision_face import Sweep,Face,synthetic_cases


def compare(executable,library):
    original=OriginalEdges(executable);native=c.CDLL(str(library.resolve()))
    vector=c.c_float*3
    native.messiah_collision_boundary.argtypes=[c.POINTER(Sweep),c.POINTER(Face),c.c_uint32,c.c_int,c.POINTER(vector),c.c_uint,c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.c_float]
    stats=dict(cases=0,hits=0,triangle_hits=0,quad_hits=0,multiple_updates=0,vertex_updates=0,edge_updates=0)
    for case,(vertices,n,source,metadata,special) in enumerate(synthetic_cases()):
        corners=3 if metadata[6]==255 and metadata[7]==255 else 4
        start,end=source.start,source.end
        delta=[end[i]-start[i] for i in range(3)];scale=sum(x*x for x in delta)**.5
        direction=vector(*(x/scale for x in delta));center=vector(*((start[i]+end[i])/2 for i in range(3)))
        global_scale=scale if case%3 else scale*.3;lower=.9 if case%2 else 0
        expected=original.run(start,end,source.radius,source.upper,lower,special,global_scale,
                              polygon=vertices[:corners],polygon_normal=n)
        sweep=Sweep(start,end,direction,source.radius,scale,lower,source.upper,9,vector(7,8,9))
        face=Face.from_buffer_copy(bytes([0xa5])*c.sizeof(Face))
        result=native.messiah_collision_boundary(c.byref(sweep),c.byref(face),0x10001000,special,vertices,corners,n,center,scale/2+source.radius,global_scale)
        if result!=expected['hit']:raise ValueError(f'Hit mismatch {case}: {result}/{expected}')
        query=bytearray(original.query_after)
        struct.pack_into('<ffI',query,4,sweep.upper,sweep.lower,sweep.response_marker)
        for offset,v in ((0x14,sweep.start),(0x20,sweep.end),(0x2c,sweep.direction),(0x64,sweep.normal)):
            struct.pack_into('<3f',query,offset,*v)
        struct.pack_into('<f',query,0x38,sweep.scale);struct.pack_into('<f',query,0x48,sweep.radius)
        if bytes(query)!=original.query_after:raise ValueError(f'Query mismatch {case}')
        contact=struct.pack('<I',face.object)+bytes(face.metadata)+struct.pack('<I4fI',face.corners,*face.edges,face.special_object)
        if contact!=original.globals_after:raise ValueError(f'Contact mismatch {case}')
        stats['cases']+=1;stats['hits']+=result
        stats['triangle_hits' if corners==3 else 'quad_hits']+=result
        stats['multiple_updates']+=len(expected['branches'])>1
        stats['vertex_updates']+=expected['branches'].count('vertex')
        stats['edge_updates']+=expected['branches'].count('edge')
    return dict(result='PASS',**stats,scope='Full original 0x428260 versus native interleaved boundary routine. All mapped query/contact bytes compared; prepared synthetic polygons, no face caller gating or actor response.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
