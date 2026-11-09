"""Check AI class construction and initial action ID copies against original code."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_actor_queries import Instance
from cmp import read_cmp

def check(executable,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_EBP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base;header=base+4096;ai=base+8192;stack=base+32768;allocator=base+61440;action=base+16384
    uc.mem_map(base,65536);uc.mem_write(0x4fda64,struct.pack('<I',allocator))
    allocations=[]
    def allocate(uc,address,size,context):
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<II',uc.mem_read(sp,8))
        if n not in (0x1bc,64) or len(allocations)>1:raise ValueError('Unexpected allocation')
        pointer=ai+len(allocations)*4096;allocations.append(n);uc.mem_write(pointer,b'\xa5'*n)
        uc.reg_write(UC_X86_REG_EAX,pointer);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    uc.hook_add(UC_HOOK_CODE,allocate,begin=allocator,end=allocator)
    data=cmp_path.read_bytes();layout=read_cmp(data);offset=next(s['offset'] for s in layout['sections'] if s['section']=='header_3_records')
    headers=[]
    for i in range(layout['header'][3]):
        headers.append(data[offset:offset+542]);offset+=542+struct.unpack_from('<I',data,offset)[0]
    rng=random.Random(182)
    for i in range(512):
        h=bytearray(542);h[8]=i%256;struct.pack_into('<I',h,0x104,rng.getrandbits(32));headers.append(h)
    fn=c.CDLL(str(library.resolve())).messiah_actor_instance_init
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(Instance)]
    present=0
    for i,h in enumerate(headers):
        allocations.clear();uc.mem_write(actor,bytes(1024));uc.mem_write(header,bytes(h));uc.mem_write(actor+0x18d,bytes([h[8]]))
        for reg,value in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EBX,actor),(UC_X86_REG_EBP,header)):uc.reg_write(reg,value)
        uc.emu_start(0x442b51,0x442c5b,timeout=100000,count=2000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x442c5b:raise ValueError('AI constructor bound')
        pointer=struct.unpack('<I',uc.mem_read(actor+0x258,4))[0];expected_class=struct.unpack('<I',uc.mem_read(pointer+0x160,4))[0] if pointer else 0
        initial=(0,1,32767,32768,65535,rng.randrange(65536))[i%6]
        uc.mem_write(action,struct.pack('<H',initial)+b'\xa5'*50)
        for reg,value in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,actor),(UC_X86_REG_EAX,action)):uc.reg_write(reg,value)
        uc.emu_start(0x4456d8,0x4456eb,timeout=100000,count=20)
        expected_action=struct.unpack('<H',uc.mem_read(actor+0x182,2))[0]
        fixture=bytearray(642);struct.pack_into('<I',fixture,12,1);struct.pack_into('<I',fixture,20,1)
        fixture[44:586]=h;struct.pack_into('<I',fixture,44,0);struct.pack_into('<H',fixture,48,1)
        struct.pack_into('<HHHH',fixture,590,1,1,0,initial)
        source=c.create_string_buffer(bytes(fixture));out=Instance()
        if fn(source,len(fixture),1,c.byref(out)):raise ValueError('Native initialization failed')
        if (out.has_ai,out.ai_class,out.current_action)!=(bool(pointer),expected_class,expected_action):raise ValueError(f'Constructor mismatch {i}')
        if out.header_class!=struct.unpack_from('<I',h,0x104)[0]:raise ValueError('Immutable header class mismatch')
        if allocations!=([0x1bc,64] if pointer else []):raise ValueError('Allocation branch mismatch')
        present+=bool(pointer)
    return dict(result='PASS',cases=len(headers),ai_present=present,real_headers=layout['header'][3],
        scope='Original 442b51..442c5b including 4b82f0, allocator-only replacement; isolated 4456d8 ID copy. Native constructor snapshot, not animation resource loading or full actor/gameplay.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.cmp,a.library),indent=2))
