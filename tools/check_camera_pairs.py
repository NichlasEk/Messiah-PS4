"""Compare original Camera/Target operands, transition policy and override writes."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_scalar_runtime import Scope
from check_camera_clearance import Camera
class Controls(c.Structure):
    _fields_=[('interpolate',c.c_uint8),('override_enabled',c.c_uint32),('override_distance',c.c_float)]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;target=base+16384;frame=base+49152
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3');uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob));uc.mem_write(0x5ce300,struct.pack('<I',target))
    lib=c.CDLL(str(library.resolve()));decode=lib.messiah_script_camera_pair_decode
    decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_float),c.POINTER(c.c_float)]
    write=lib.messiah_camera_pair;write.argtypes=[c.POINTER(Camera),c.POINTER(Controls),c.c_uint8,c.c_float,c.c_float]
    mapping={'ground_clearance':0x1c4,'distance':0x1a8,'angle':0x1b0,'current_distance':0x1a4,'current_angle':0x1ac,
             'target_distance':0x1b8,'target_angle':0x1c0,'current_target_distance':0x1b4,'current_target_angle':0x1bc}
    rng=random.Random(1516);cases=3600
    for case in range(cases):
        kind=15+case%2;flags=(0,1,16)[(case//2)%3]|(0,2,32)[(case//6)%3]
        op=bytearray(32);op[0]=kind;op[1]=flags
        struct.pack_into('<i',op,4,0 if flags&0x11 else rng.randrange(-2147483648,2147483648))
        struct.pack_into('<h',op,8,1 if flags&0x22 else (-32768,32767,-1,70,rng.randrange(-32768,32768))[case%5])
        tables=[]
        for t in range(2):
            entries=b''
            for i in range(2):
                bits=(0,0x80000000,0x7f800000,0x7fc00000,rng.getrandbits(32))[(case+t+i)%5]
                entries+=struct.pack('<HBBI',0,(0,1,4)[(case//18+t+i)%3],0,bits)
            tables.append(entries)
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);scope=Scope(c.addressof(lb),c.addressof(gb),None,2,2,0)
        camera=Camera();c.memset(c.byref(camera),0xa5,c.sizeof(camera));camera.valid=0
        controls=Controls();controls.interpolate=(case//54)%2;controls.override_enabled=(case//108)%2
        override_bits=(0,0x80000000,0x3f800000,0xbf800000,0x7fc00000,0x7f800000)[(case//216)%6]
        c.memmove(c.addressof(controls)+Controls.override_distance.offset,struct.pack('<I',override_bits),4)
        uc.mem_write(0x4f89d8,bytes([controls.interpolate]));uc.mem_write(0x7fdd80,struct.pack('<I',controls.override_enabled));uc.mem_write(0x7fdb18,struct.pack('<I',override_bits))
        uc.mem_write(target,b'\xa5'*512);uc.mem_write(base,bytes(op));uc.mem_write(local,tables[0]);uc.mem_write(glob,tables[1]);actor_before=bytes(uc.mem_read(actor,0x274))
        uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',base))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192)
        uc.emu_start(0x459430 if kind==15 else 0x4594f0,0x45ea56,timeout=1000000,count=3000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56:raise ValueError('Original bound')
        distance=c.c_float();angle=c.c_float();source=c.create_string_buffer(bytes(op))
        if decode(source,32,c.byref(scope),c.byref(distance),c.byref(angle)) or write(c.byref(camera),c.byref(controls),kind,distance,angle):raise ValueError('Native failure')
        native=bytes(camera);expected=bytearray(b'\xa5'*512)
        for name,offset in mapping.items():
            start=getattr(Camera,name).offset;value=native[start:start+4]
            if value!=bytes(uc.mem_read(target+offset,4)):raise ValueError(f'Field mismatch {case}/{name}')
            expected[offset:offset+4]=value
        if bytes(uc.mem_read(target,512))!=expected or bytes(uc.mem_read(actor,0x274))!=actor_before:raise ValueError('Unrelated target field changed')
        if bytes(controls)[8:12]!=bytes(uc.mem_read(0x7fdb18,4)):raise ValueError(f'Override mismatch {case}')
        valid=(2 if kind==15 else 8)|((4 if kind==15 else 16) if not controls.interpolate else 0)
        if camera.valid!=valid:raise ValueError('Native validity mismatch')
    return dict(result='PASS',cases=cases,scope='Original459430 Camera/4594f0 Target through45ea56, both operands, immediate/interpolated writes and override branch. No hooks; no smoothing step or rendered camera verification.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
