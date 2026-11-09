"""Compare explicit collision-state queries with original query dispatcher."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;stack=actor+32768;output=actor+4096;stop=actor+61440
    uc.mem_map(actor,65536)
    class State(c.Structure):_fields_=[('angle',c.c_int16),('face_angle',c.c_int16),('material_flags',c.c_uint32),('valid',c.c_uint32)]
    native=c.CDLL(str(library.resolve()));native.messiah_collision_query.argtypes=[c.POINTER(State),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    rng=random.Random(18)
    cases=[(a,-1,0xffffffff,m) for a in (-32768,-1,0,1,32767) for m in (0,1,-1,-2147483648)]
    cases.extend((rng.randrange(-32768,32768),rng.randrange(-32768,32768),rng.getrandbits(32),rng.randrange(-2147483648,2147483648)) for _ in range(1000))
    count=0
    for angle,face,material,mask in cases:
        state=State(angle,face,material,7)
        uc.mem_write(actor+0x1b8,struct.pack('<hh',angle,face));uc.mem_write(actor+0x1cc,struct.pack('<I',material))
        for query in (18,44,26):
            uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,query,mask,output));uc.reg_write(UC_X86_REG_ESP,stack)
            uc.emu_start(0x44e1f0,stop,timeout=100_000,count=1000)
            if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original query exceeded bound')
            expected=c.c_int32(uc.reg_read(UC_X86_REG_EAX)).value;actual=c.c_int32()
            if native.messiah_collision_query(c.byref(state),query,mask,c.byref(actual)) or actual.value!=expected:
                raise ValueError(f'Query mismatch id={query}')
            count+=1
    return {'comparisons':count,'result':'PASS','scope':'Explicit actor collision snapshots only; collision generation and gameplay are not verified.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
