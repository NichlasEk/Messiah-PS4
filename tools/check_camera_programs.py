"""Load real CMP camera commands using stable resource/operation identities."""
import argparse,ctypes as c,json,struct
from pathlib import Path
from cmp import read_cmp
from check_scalar_runtime import Program,Span,Links,Command

def check(path,library):
    data=path.read_bytes();events=[];read_cmp(data,event_visitor=lambda *e:events.append(e))
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_cmp_load_program.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Program)]
    lib.messiah_world_actors_create.argtypes=[c.c_size_t,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_world_actors_destroy.argtypes=[c.c_void_p]
    lib.messiah_world_camera_program_load.argtypes=[c.c_void_p,c.c_uint32,c.c_void_p,c.c_size_t,c.POINTER(Program),c.c_size_t,c.c_size_t]
    lib.messiah_world_camera_command_state.argtypes=[c.c_void_p,c.c_uint64,c.POINTER(c.c_size_t),c.POINTER(c.c_uint8),c.c_size_t]
    world=c.c_void_p();assert not lib.messiah_world_actors_create(1,100000,c.byref(world))
    ordinal=0;wanted=[];programs=0;commands=0;named=0
    try:
        for kind,offset,length,count in events:
            if kind==3 and data[offset]==60:wanted.append(offset)
            if kind!=1:continue
            if wanted:
                p=Program();assert lib.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p)) in (0,-2)
                records=c.create_string_buffer(p.command_count*32);links=(Links*p.command_count)();nodes=(Command*p.command_count)();ops=(Span*p.operation_count)()
                p.records=c.addressof(records);p.links=links;p.commands=nodes;p.operations=ops
                p.command_capacity=p.command_count;p.operation_capacity=p.operation_count
                assert not lib.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p))
                assert not lib.messiah_world_camera_program_load(world,1,data,len(data),c.byref(p),10000000,10000000),ordinal
                for at in wanted:
                    index=c.c_size_t(99);pending=c.c_uint8(99)
                    assert not lib.messiah_world_camera_command_state(world,(1<<32)|at,c.byref(index),c.byref(pending),100000)
                    assert index.value==struct.unpack_from('<I',data,at+4)[0]
                    assert pending.value==bool(data[at+1]&0x88)
                    commands+=1;named+=pending.value
                programs+=1
            wanted=[];ordinal+=1
    finally:lib.messiah_world_actors_destroy(world)
    return dict(result='PASS',programs=programs,commands=commands,named=named,scope='Real CMP native program loader -> atomic camera command registration, Python event offsets and serialized index/name state. No sequence activation or original executable comparison.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('cmp',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.library),indent=2))
