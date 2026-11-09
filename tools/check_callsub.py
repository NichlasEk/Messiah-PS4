"""Original CallSub lookup, parameter binding, scalar execution and restoration."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from check_scalar_runtime import Program,Links,Command,Span,Scope,Report


def compare(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;ops=base+4096;sub=base+8192;actor=base+12288;local=base+16384;glob=base+20480
    params=base+24576;prior=params+1024;result=prior+1024;stack=base+0x30000;stop=base+0x3f000
    uc.mem_map(base,0x40000);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    subrecord=bytearray(28);struct.pack_into('<H',subrecord,0,8);struct.pack_into('<I',subrecord,12,base+32)
    uc.mem_write(sub,bytes(subrecord));uc.mem_write(0x5d25a0,struct.pack('<I',sub))
    native=c.CDLL(str(library.resolve()))
    lookup_type=c.CFUNCTYPE(c.c_void_p,c.c_void_p,c.c_uint16)
    class Calls(c.Structure):_fields_=[('lookup',lookup_type),('context',c.c_void_p),('max_call_depth',c.c_uint),('fault',c.c_void_p),('query',c.c_void_p),('print',c.c_void_p),('suppress_print',c.c_int),('actor_flag',c.c_void_p),('direction',c.c_void_p),('state',c.c_void_p),('camera_ground_clearance',c.c_void_p),('camera_pair',c.c_void_p),('spawn_action',c.c_void_p),('vector_operation',c.c_void_p),('nearby',c.c_void_p),('script_flag',c.c_void_p),('ai_vision',c.c_void_p),('ai_update',c.c_void_p),('check_triggers',c.c_void_p),('interact',c.c_void_p),('ai_target_check',c.c_void_p),('light_operation',c.c_void_p),('aim',c.c_void_p),('rotation_delta',c.c_void_p),('animation_velocity',c.c_void_p),('rotation_scale',c.c_void_p),('init_actor',c.c_void_p),('attached_actors',c.c_void_p),('reset_offset',c.c_void_p),('scalar_random',c.c_void_p),('material_effect',c.c_void_p),('camera_timeline',c.c_void_p),('camera_sequence',c.c_void_p)]
    native.messiah_cmp_load_program.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Program)]
    native.messiah_run_script_calls.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Program),c.POINTER(Scope),c.c_void_p,
                                             c.POINTER(Calls),c.POINTER(c.c_size_t),c.POINTER(Report)]
    count=0
    cases=[(code,dest,source) for code in (8,10,11,12,13) for dest in (1,16) for source in (0,1,16)]
    cases.append((10,None,None))
    for code,dest,source in cases:
        parameter_bytes=b'' if dest is None else struct.pack('<HfHf',dest,1.,source,2.75 if source==0 else 0.)
        caller=bytearray(32);callee=bytearray(32);caller[16]=callee[16]=1
        call=bytearray(32);call[0]=32;struct.pack_into('<I',call,4,8);struct.pack_into('<I',call,16,len(parameter_bytes)//6)
        scalar=bytearray(32);scalar[0]=17;scalar[1]=3 if dest is not None else 0
        struct.pack_into('<f',scalar,4,1. if dest is not None else 2.);struct.pack_into('<H',scalar,10,code)
        header=bytearray(44);header[24]=2
        first=bytearray(28);first[0]=7;first[12]=1
        second=bytearray(28);second[0]=8;second[12]=1
        data=bytes(header+first+caller+call+parameter_bytes+second+callee+scalar+bytes(28))
        arrays=[];programs=[]
        for ordinal in range(2):
            records=c.create_string_buffer(32);links=(Links*1)();commands=(Command*1)();spans=(Span*1)()
            p=Program(c.addressof(records),links,commands,spans,1,1)
            if native.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p)):raise ValueError('Native load failed')
            arrays.append((records,links,commands,spans));programs.append(p)
        @lookup_type
        def lookup(context,identifier):return c.addressof(programs[1]) if identifier==8 else None
        calls=Calls(lookup,None,8)
        local_bytes=struct.pack('<HBBfHBBf',0,1,0,4.,0,1,0,10.)
        global_bytes=struct.pack('<HBBfHBBf',0,1,0,6.,0,1,0,20.)
        prior_bytes=struct.pack('<HfHf',0,77.,0,88.)
        local_buffer=c.create_string_buffer(local_bytes);global_buffer=c.create_string_buffer(global_bytes);prior_buffer=c.create_string_buffer(prior_bytes)
        scope=Scope(c.addressof(local_buffer),c.addressof(global_buffer),c.addressof(prior_buffer),2,2,2)
        uc.mem_write(local,local_bytes);uc.mem_write(glob,global_bytes);uc.mem_write(prior,prior_bytes)
        if parameter_bytes:uc.mem_write(params,parameter_bytes)
        uc.mem_write(0x5ce328,struct.pack('<I',prior));uc.mem_write(result,struct.pack('<i',1))
        original_nodes=bytearray(caller+callee);struct.pack_into('<I',original_nodes,16,ops);struct.pack_into('<I',original_nodes,48,ops+32)
        original_call=bytearray(call);struct.pack_into('<I',original_call,16,params if parameter_bytes else 0)
        uc.mem_write(base,bytes(original_nodes));uc.mem_write(ops,bytes(original_call+scalar))
        uc.mem_write(stack,struct.pack('<IIIII',stop,actor,base,0,result));uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x461460,stop,timeout=1_000_000,count=100000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        budget=c.c_size_t(1000);report=Report()
        status=native.messiah_run_script_calls(data,len(data),c.byref(programs[0]),c.byref(scope),None,c.byref(calls),c.byref(budget),c.byref(report))
        if status or local_buffer.raw[:16]!=uc.mem_read(local,16) or global_buffer.raw[:16]!=uc.mem_read(glob,16):
            raise ValueError(f'CallSub mismatch code={code} dest={dest} source={source} status={status}')
        if scope.parameters!=c.addressof(prior_buffer) or struct.unpack('<I',uc.mem_read(0x5ce328,4))[0]!=prior:
            raise ValueError('Parameter context not restored')
        if prior_buffer.raw[:12]!=prior_bytes or uc.mem_read(prior,12)!=prior_bytes or report.value!=struct.unpack('<i',uc.mem_read(result,4))[0]:
            raise ValueError('CallSub state corruption')
        count+=1
    return {'cases':count,'result':'PASS','scope':'Original lazy lookup and real scalar callees; local/global/immediate parameters and zero-parameter calls; no gameplay proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
