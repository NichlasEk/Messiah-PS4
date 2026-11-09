"""Compare complete original first-edge branch with native contact state."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
from check_collision_face import Sweep
import random
import struct


def compare(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;obj=base+4096;meta=obj+256;verts=base+8192;normal=verts+128;stack=base+32768
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    native=c.CDLL(str(library.resolve())).messiah_collision_edge
    vector=c.c_float*3;native.argtypes=[c.POINTER(Sweep)]+[c.POINTER(c.c_float)]*3
    rng=random.Random(0x4286c3);hits=0
    for case in range(6000):
        a=vector(*(rng.uniform(-1e4,1e4) for _ in range(3)))
        b=vector(*(a[i]+rng.uniform(-100,100) for i in range(3))) if case%20 else vector(*a)
        n=vector(*(rng.uniform(-2,2) for _ in range(3)))
        start=vector(*(a[i]+rng.uniform(-100,100) for i in range(3)))
        end=vector(*(a[i]+rng.uniform(-100,100) for i in range(3)))
        radius=c.c_float(rng.uniform(.1,100)).value
        upper=c.c_float(rng.uniform(.1,1.2)).value
        scale=c.c_float(sum((end[i]-start[i])**2 for i in range(3))**.5).value
        uc.emu_start(base+60000,base+60002,count=1)
        query=bytearray(256);struct.pack_into('<f',query,4,upper);struct.pack_into('<I',query,12,9)
        struct.pack_into('<f',query,0x38,scale);struct.pack_into('<f',query,0x48,radius)
        struct.pack_into('<3f',query,0x64,7,8,9)
        struct.pack_into('<3f',query,0x14,*start);struct.pack_into('<3f',query,0x20,*end)
        # Radius-zero broad-phase sphere skips vertex roots; body radius stays positive.
        uc.mem_write(base,bytes(query));uc.mem_write(obj,bytes(248))
        uc.mem_write(meta,struct.pack('<4H',0,1,2,3)+bytes(60))
        uc.mem_write(verts,bytes(a)+bytes(b)+bytes(b)+bytes(a));uc.mem_write(normal,bytes(n))
        uc.mem_write(stack,struct.pack('<9I',base+61440,base,obj,meta,verts,verts+12,verts+24,verts+36,normal))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x428260,0x428b9a,timeout=1_000_000,count=2000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x428b9a:raise ValueError('Execution bound')
        frame=uc.reg_read(UC_X86_REG_ESP)
        expected=struct.unpack('<I',uc.mem_read(frame+0x100,4))[0]
        sweep=Sweep(start,end,vector(0,0,0),radius,scale,0,upper,9,vector(7,8,9))
        result=native(c.byref(sweep),a,b,n)
        if result!=expected:raise ValueError(f'Hit mismatch {case}: {result}/{expected}')
        after=bytes(uc.mem_read(base,256))
        struct.pack_into('<f',query,4,sweep.upper);struct.pack_into('<I',query,12,sweep.response_marker)
        struct.pack_into('<3f',query,0x64,*sweep.normal)
        if bytes(query)!=after:raise ValueError(f'Contact mismatch {case}: {list(sweep.normal)} / {struct.unpack_from("<3f",after,0x64)}')
        hits+=result
    return dict(result='PASS',cases=6000,hits=hits,scope='Original complete first-edge branch, with vertex broad phase rejecting. Query state byte comparison; no polygon iteration or actor response.')



if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
