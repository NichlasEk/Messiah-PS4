"""Compare original response iteration with optional actor auxiliary state."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_collision_face import Sweep


class Motion(c.Structure):
    _fields_=[('direction',c.c_float*3),('scale',c.c_float),('projected',c.c_double*3)]


def compare(executable,library,auxiliary=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_ESI,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;frame=base+32768
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    fn=getattr(c.CDLL(str(library.resolve())), 'messiah_collision_response_motion' if auxiliary else 'messiah_collision_response_step')
    fn.argtypes=[c.POINTER(Sweep),c.c_uint,c.POINTER(c.c_uint32)]+([c.POINTER(Motion)] if auxiliary else [])
    vector=c.c_float*3;rng=random.Random(0x42a73a);responses=0;last=0
    for case in range(6000):
        start=vector(*(rng.uniform(-1e4,1e4) for _ in range(3)))
        direction=vector(*(rng.uniform(-1,1) for _ in range(3)))
        normal=vector(*(rng.uniform(-1,1) for _ in range(3)))
        scale=c.c_float(10**rng.uniform(-3,3)).value
        upper=c.c_float(1 if case%7==0 else 0 if case%11==0 else rng.random()).value
        end=vector(*(start[i]+scale*direction[i] for i in range(3)))
        sweep=Sweep(start,end,direction,.5,scale,0,upper,9,normal)
        before=Sweep.from_buffer_copy(sweep);iterations=1+case%4;flags=c.c_uint32(case&255)
        motion=Motion(vector(3,4,5),0 if case%3==0 else -1 if case%3==1 else rng.uniform(.001,4),
                      (c.c_double*3)(*(0 if case%2 else rng.uniform(-1,1) for _ in range(3))))
        uc.mem_write(base+16,bytes(motion)[:16])
        uc.mem_write(frame+0x220,bytes(motion)[16:])
        uc.emu_start(base+60000,base+60002,count=1)
        uc.mem_write(0x5b1934,struct.pack('<f',upper))
        uc.mem_write(0x5b1944,bytes(start));uc.mem_write(0x5b1950,bytes(end))
        uc.mem_write(0x5b195c,bytes(direction));uc.mem_write(0x5b1968,struct.pack('<f',scale))
        uc.mem_write(0x5b1994,bytes(normal));uc.mem_write(base,bytes(flags))
        uc.mem_write(frame+0x204,struct.pack('<I',base))
        uc.reg_write(UC_X86_REG_ESP,frame);uc.reg_write(UC_X86_REG_EBP,base+16 if auxiliary else 0);uc.reg_write(UC_X86_REG_ESI,iterations)
        uc.emu_start(0x42a73a,0x42a948,timeout=1_000_000,count=2000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x42a948:raise ValueError('Original exceeded bound')
        result=fn(c.byref(sweep),iterations,c.byref(flags),*([c.byref(motion)] if auxiliary else []))
        if auxiliary and bytes(motion)!=bytes(uc.mem_read(base+16,16))+bytes(uc.mem_read(frame+0x220,24)):
            raise ValueError(f'Auxiliary state mismatch {case}')
        if result!=int(upper!=1):raise ValueError('Status mismatch')
        expected=bytes(uc.mem_read(0x5b1944,40))
        actual=bytes(sweep.start)+bytes(sweep.end)+bytes(sweep.direction)+struct.pack('<f',sweep.scale)
        if actual!=expected or bytes(flags)!=bytes(uc.mem_read(base,4)):
            raise ValueError(f'Response mismatch {case}: {list(sweep.end)}/{struct.unpack_from("<3f",expected,12)}; directions {list(sweep.direction)}/{struct.unpack_from("<3f",expected,24)}')
        if sweep.upper!=before.upper or bytes(sweep.normal)!=bytes(before.normal) or sweep.response_marker!=before.response_marker:raise ValueError('Unexpected contact mutation')
        responses+=result;last+=bool(result and iterations==1)
    return dict(result='PASS',cases=6000,responses=responses,last_iteration_responses=last,
                auxiliary=auxiliary, scope='Original 0x42a73a..0x42a948 response arithmetic. Exact movement/flags and optional auxiliary record/scratch bytes; no scene query or actor state.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    p.add_argument('--auxiliary',action='store_true')
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library,a.auxiliary),indent=2))
