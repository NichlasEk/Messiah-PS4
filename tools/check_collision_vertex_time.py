"""Compare original vertex root selection with native stored-double calculation."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+32768;query=base+4096
    uc.mem_map(base,65536);uc.mem_write(base,b'\xdb\xe3') # fninit between isolated blocks
    def stop(uc,address,size,user):uc.emu_stop()
    uc.hook_add(UC_HOOK_CODE,stop,begin=0x4285de,end=0x4285de)
    uc.hook_add(UC_HOOK_CODE,stop,begin=0x4286c3,end=0x4286c3)
    native=c.CDLL(str(library.resolve())).messiah_collision_vertex_time
    native.argtypes=[c.c_double,c.c_double,c.c_double,c.c_float,c.POINTER(c.c_double)]
    cases=[(1,-1,.25,1),(1,-1,.25,.25),(1,1,.25,1),(1,-1,1,1),
           (1,-1,.25,0),(1,-1,.25,-1),(1,-1,.25,2),(1e308,0,5e-324,2),(1e308,0,5e-324,1)]
    rng=random.Random(0x4284dd)
    for _ in range(10000):
        a=10**rng.uniform(-12,12)
        b=rng.uniform(-4,4)*a
        d=10**rng.uniform(-12,12)*a*a
        cases.append((a,b,d,rng.uniform(0,1.5)))
    hits=0
    for a,b,d,upper in cases:
        uc.emu_start(base,base+2,count=1)
        uc.mem_write(stack+0x140,struct.pack('<d',a));uc.mem_write(stack+0x178,struct.pack('<d',b))
        uc.mem_write(stack+0x138,struct.pack('<d',d));uc.mem_write(query+4,struct.pack('<f',upper))
        uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EBP,query)
        uc.emu_start(0x4284dd,0x4286c3,timeout=1_000_000,count=200)
        pc=uc.reg_read(UC_X86_REG_EIP)
        if pc not in (0x4285de,0x4286c3):raise ValueError(f'Execution bound at {pc:x}')
        hit=int(pc==0x4285de);fraction=c.c_double(77)
        result=native(a,b,d,upper,c.byref(fraction))
        if result!=hit:raise ValueError(f'Hit mismatch {a,b,d,upper}: {result}/{hit}')
        if hit:
            if bytes(fraction)!=bytes(uc.mem_read(stack+0x198,8)):raise ValueError('Stored fraction mismatch')
            hits+=1
        elif fraction.value!=77:raise ValueError('Miss overwrote output')
    return dict(result='PASS',cases=len(cases),hits=hits,scope='Original vertex root block from stored a,b,positive discriminant; byte-exact selected double. Excludes coefficient generation, broad phase and normal/state writes.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
