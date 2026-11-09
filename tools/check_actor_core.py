"""Check native actor core initialization against the original header-copy block."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from cmp import read_cmp
from check_cmp_actors import Actor

class Core(c.Structure):
    _fields_=[('flags',c.c_uint32),('header_flags',c.c_uint16),('body_radius',c.c_uint16),('feet_radius',c.c_uint16),
              ('field1bc',c.c_int16),('health',c.c_int16),('health_limit',c.c_int16),
              ('class_bits',c.c_uint8),('type',c.c_uint8),('field213',c.c_uint8),('field1c0',c.c_uint8),
              ('scale',c.c_float),('body_offset',c.c_float),('feet_offset',c.c_float),('gravity',c.c_float),('terminal_velocity',c.c_float)]

def check(executable,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;stack=base+32768
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_core_from_header
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Core)]
    data=cmp_path.read_bytes();layout=read_cmp(data)
    offset=next(s['offset'] for s in layout['sections'] if s['section']=='header_3_records')
    cases=[]
    for _ in range(layout['header'][3]):
        cases.append(data[offset:offset+542]);offset+=542+struct.unpack_from('<I',data,offset)[0]
    rng=random.Random(0x442a00)
    for i in range(2048):
        h=bytearray(rng.randbytes(542));h[8]=0x20 if i%2 else 8;h[9]=(i//2)%256
        if i%3==0:struct.pack_into('<H',h,36,0)
        struct.pack_into('<ff',h,40,rng.uniform(-100,100),rng.uniform(-1000,1000));cases.append(bytes(h))
    mapping=[('flags',8,4),('header_flags',0x180,2),('body_radius',0x19c,2),('feet_radius',0x19e,2),
             ('field1bc',0x1bc,2),('health',0x1dc,2),('health_limit',0x1de,2),('class_bits',0x18c,1),
             ('type',0x18d,1),('field213',0x213,1),('field1c0',0x1c0,1),('scale',0x198,4),
             ('body_offset',0x1a4,4),('feet_offset',0x1b0,4),('gravity',0x148,4),('terminal_velocity',0x14c,4)]
    for i,h in enumerate(cases):
        state=Core();state.flags=rng.getrandbits(32)
        uc.mem_write(base,h);uc.mem_write(actor,bytes(0x274));uc.mem_write(actor+20,struct.pack('<I',base))
        uc.mem_write(actor+8,struct.pack('<I',state.flags));uc.mem_write(stack,struct.pack('<II',0,actor))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x442a00,0x442af5,timeout=1000000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x442af5:raise ValueError('Execution bound')
        source=c.create_string_buffer(h)
        if fn(source,len(h),c.byref(state)):raise ValueError(f'Native failed {i}')
        actual=bytes(state)
        for field,o,n in mapping:
            a=getattr(Core,field).offset
            if actual[a:a+n]!=bytes(uc.mem_read(actor+o,n)):raise ValueError(f'Mismatch {i}/{field}')
    lookup=lib.messiah_actor_core_from_cmp;lookup.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(Actor),c.POINTER(Core)]
    source=c.create_string_buffer(data);definition=Actor();bob=Core()
    if lookup(source,len(data),1439,c.byref(definition),c.byref(bob)):raise ValueError('Bob lookup failed')
    return dict(result='PASS',cases=len(cases),real_headers=layout['header'][3],
                bob={k:getattr(bob,k) for k in ('body_radius','feet_radius','body_offset','feet_offset','gravity','terminal_velocity','health','scale')},
                scope='Original 442a00..442af5 with both scale branches; exact field bytes. No model/AI allocation or full actor constructor.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.cmp,a.library),indent=2))
