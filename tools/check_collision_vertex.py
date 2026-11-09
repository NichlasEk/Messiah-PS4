"""Compare complete first-vertex branch with original broad phase/state writes."""
import argparse
import ctypes as c
import json
from pathlib import Path
import random
import struct
from probe_collision_edges import OriginalEdges
from check_collision_face import Sweep,Face


def compare(executable,library):
    original=OriginalEdges(executable);native=c.CDLL(str(library.resolve()))
    vector=c.c_float*3
    native.messiah_collision_vertex.argtypes=[c.POINTER(Sweep),c.POINTER(Face),c.c_uint32,c.c_int,c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.c_float]
    rng=random.Random(4283);hits=0
    for case in range(6000):
        x,y=rng.uniform(-1,1),rng.uniform(-1,1)
        start=vector(x,y,rng.uniform(-4,-.1));end=vector(x+rng.uniform(-1,1),y+rng.uniform(-1,1),rng.uniform(.1,4))
        vertex=vector(*(rng.uniform(-1e4,1e4) if case%2 else 0 for _ in range(3)))
        start=vector(*(start[i]+vertex[i] for i in range(3)))
        end=vector(*(end[i]+vertex[i] for i in range(3)))
        radius=c.c_float(rng.uniform(.01,1.5)).value
        upper=c.c_float(rng.uniform(.1,1.2)).value;lower=.9 if case%2 else 0
        # Use float-stored endpoints for both executions.
        delta=[end[i]-start[i] for i in range(3)];scale=sum(x*x for x in delta)**.5
        direction=vector(*(x/scale for x in delta));center=vector(*((start[i]+end[i])/2 for i in range(3)))
        global_scale=scale if case%3 else scale*.3;special=case%2
        expected=original.run(start,end,radius,upper,lower,special,global_scale,vertex_only=True,vertex=vertex)
        sweep=Sweep(start,end,direction,radius,scale,lower,upper,9,vector(7,8,9))
        face=Face.from_buffer_copy(bytes([0xa5])*c.sizeof(Face))
        result=native.messiah_collision_vertex(c.byref(sweep),c.byref(face),0x10001000,special,vertex,center,scale/2+radius,global_scale)
        if result!=expected['hit']:raise ValueError(f'Hit mismatch {case}: {result}/{expected}')
        if bytes(sweep.normal)!=original.query_after[0x64:0x70] or struct.pack('<fI',sweep.upper,sweep.response_marker)!=original.query_after[4:8]+original.query_after[12:16]:
            raise ValueError(f'State mismatch {case}: {list(sweep.normal)}/{expected}')
        if struct.pack('<I',face.special_object)!=original.globals_after[92:96]:raise ValueError('Special-object mismatch')
        # Other contact fields must be untouched, including object and metadata.
        before=bytearray([0xa5]*c.sizeof(Face));before[4:8]=struct.pack('<I',face.special_object)
        if bytes(face)!=bytes(before):raise ValueError('Unexpected contact mutation')
        hits+=result
    return dict(result='PASS',cases=6000,hits=hits,scope='Original first vertex branch including broad phase, coefficients, root selection and query/special-object writes. Following edge and polygon loop excluded.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
