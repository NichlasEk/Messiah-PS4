"""Compare camera ground-clearance operands and shared-target writes with original."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_scalar_runtime import Scope
class Camera(c.Structure):
    _fields_=[('ground_clearance',c.c_float),('valid',c.c_uint32)]+[(name,c.c_float) for name in ('distance','angle','current_distance','current_angle','target_distance','target_angle','current_target_distance','current_target_angle')]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;cameras=[base+16384,base+20480];frame=base+49152
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3');uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    lib=c.CDLL(str(library.resolve()));decode=lib.messiah_script_camera_clearance_decode
    decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_float)]
    write=lib.messiah_camera_ground_clearance;write.argtypes=[c.POINTER(Camera),c.c_float]
    rng=random.Random(38);cases=3000
    for case in range(cases):
        flags=(0,1,16)[case%3];integer=rng.randrange(-2147483648,2147483648) if not flags else 0
        bits=(0,0x80000000,0x4f000000,0xcf000000,0x7f800000,0xff800000,0x7fc00000,rng.getrandbits(32))[case%8]
        entry=struct.pack('<HBBI',0,(0,1,4)[(case//3)%3],0,bits)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry);scope=Scope(c.addressof(lb),c.addressof(gb),None,1,1,0)
        op=bytearray(32);op[0]=38;op[1]=flags;struct.pack_into('<i',op,4,integer)
        selected=case%2;sentinel=b'\xa5'*512
        for address in cameras:uc.mem_write(address,sentinel)
        uc.mem_write(0x5ce300,struct.pack('<I',cameras[selected]));uc.mem_write(base,bytes(op));uc.mem_write(local,entry);uc.mem_write(glob,entry)
        actor_before=bytes(uc.mem_read(actor,0x274))
        uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',base))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192)
        uc.emu_start(0x45c0e0,0x45ea56,timeout=1000000,count=2000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56:raise ValueError('Original bound')
        expected=bytes(uc.mem_read(cameras[selected]+0x1c4,4));output=c.c_float();source=c.create_string_buffer(bytes(op));states=(Camera*2)();states[selected].valid=8
        if decode(source,32,c.byref(scope),c.byref(output)) or write(c.byref(states[selected]),output):raise ValueError('Native failure')
        if bytes(states[selected])[:4]!=expected or states[selected].valid!=9 or bytes(states[1-selected])!=bytes(c.sizeof(Camera)):raise ValueError(f'Native value/target mismatch {case}')
        changed=bytearray(sentinel);changed[0x1c4:0x1c8]=expected
        if bytes(uc.mem_read(cameras[selected],512))!=changed or bytes(uc.mem_read(cameras[1-selected],512))!=sentinel or bytes(uc.mem_read(actor,0x274))!=actor_before:raise ValueError('Original target/scope mismatch')
    return dict(result='PASS',cases=cases,scope='Original45c0e0 operand resolver and float write to explicit shared context5ce300, separate from actor; no hooks. Checks selected target and unchanged other fields, not camera collision/view rendering.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
