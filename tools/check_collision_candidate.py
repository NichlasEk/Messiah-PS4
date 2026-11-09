"""Compare fraction bounds and contact point before original containment."""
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
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;normal=base+4096;stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    captured=[]
    def candidate_ready(machine,address,size,context):
        sp=machine.reg_read(UC_X86_REG_ESP)
        captured.append((bytes(machine.mem_read(sp+0xf8,8)),bytes(machine.mem_read(sp+0x10,12))))
        machine.emu_stop()
    uc.hook_add(UC_HOOK_CODE,candidate_ready,begin=0x427c72,end=0x427c72)
    class Candidate(c.Structure):_fields_=[('fraction',c.c_double),('point',c.c_float*3)]
    native=c.CDLL(str(library.resolve()));vector=c.c_float*3;pair=c.c_float*2
    native.messiah_collision_candidate.argtypes=[c.POINTER(c.c_float)]+[c.c_float]*4+[c.POINTER(c.c_float)]*3+[c.POINTER(Candidate)]
    rng=random.Random(42790);cases=[]
    for d0,d1 in ((3,-1),(1,-1),(0,0),(2,2),(0,1),(-1,1)):
        for lower,upper in ((0,1),(.5,1),(0,.5),(-1,2),(1,0)):
            cases.append(((d0,d1),1,lower,upper,4,(0,3,0),(0,-1,0),(0,1,0)))
    for _ in range(10000):
        distances=tuple(rng.uniform(-100,100) for _ in range(2))
        vectors=[tuple(rng.uniform(-10000,10000) for _ in range(3)) for _ in range(3)]
        cases.append((distances,rng.uniform(-10,10),rng.uniform(-1,0),rng.uniform(0,2),rng.uniform(-100,100),*vectors))
    accepted=0
    for distances,radius,lower,upper,scale,start,direction,n in cases:
        radius,lower,upper,scale=[c.c_float(x).value for x in (radius,lower,upper,scale)]
        arrays=[vector(*a) for a in (start,direction,n)];distances=pair(*distances)
        uc.mem_write(base+4,struct.pack('<2f',upper,lower));uc.mem_write(base+0x48,struct.pack('<f',radius))
        uc.mem_write(base+0x38,struct.pack('<f',scale));uc.mem_write(base+0x14,bytes(arrays[0]));uc.mem_write(base+0x2c,bytes(arrays[1]));uc.mem_write(normal,bytes(arrays[2]))
        uc.mem_write(stack,struct.pack('<II2f8I',stop,base,*distances,0,0,0,0,0,0,0,normal))
        uc.reg_write(UC_X86_REG_ESP,stack);captured.clear()
        uc.emu_start(0x427b90,stop,timeout=100_000,count=1000)
        eip=uc.reg_read(UC_X86_REG_EIP)
        if eip not in (stop,0x427c72):raise ValueError('Original exceeded bound')
        result=Candidate(17,vector(19,23,29));before=bytes(result)
        status=native.messiah_collision_candidate(distances,radius,lower,upper,scale,*arrays,c.byref(result))
        if captured:
            accepted+=1
            expected_fraction,expected_point=captured[0]
            if status!=1 or struct.pack('<d',result.fraction)!=expected_fraction or bytes(result.point)!=expected_point:
                raise ValueError(f'Candidate mismatch: status={status}, fraction={result.fraction}/{struct.unpack("<d",expected_fraction)[0]}, point={list(result.point)}/{struct.unpack("<3f",expected_point)}')
        elif uc.reg_read(UC_X86_REG_EAX)!=0 or status!=0 or bytes(result)!=before:
            raise ValueError('Rejection mismatch')
    return {'result':'PASS','cases':len(cases),'candidates':accepted,
        'scope':'Exact original fraction/point at 0x427c72; stops before polygon containment and contact-state updates.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
