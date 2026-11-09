"""Compare original 0x428140 plane gate and forwarded distances, not containment."""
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
    base=0x10000000;actor=base+4096;descriptor=base+8192;vertex=base+12288;normal=vertex+16
    stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(actor+0xdc,struct.pack('<I',descriptor))
    captured=[]
    def entered_contact(machine,address,size,context):
        sp=machine.reg_read(UC_X86_REG_ESP)
        captured.append(bytes(machine.mem_read(sp+8,8)))
        machine.emu_stop()
    uc.hook_add(UC_HOOK_CODE,entered_contact,begin=0x427b90,end=0x427b90)
    native=c.CDLL(str(library.resolve()));vector=c.c_float*3
    native.messiah_collision_plane_gate.argtypes=[c.POINTER(c.c_float)]*4+[c.c_float,c.POINTER(c.c_float)]
    rng=random.Random(428140);cases=[]
    for start in (-1.,0.,1.,2.):
        for end in (-1.,0.,1.,2.):
            for radius in (0.,1.,-1.):
                cases.append(((0,start,0),(0,end,0),(0,0,0),(0,1,0),radius))
    for _ in range(10000):
        scale=2.**rng.randrange(-40,41)
        vectors=[tuple(rng.uniform(-10,10)*scale for _ in range(3)) for _ in range(3)]
        n=tuple(rng.uniform(-1,1) for _ in range(3))
        cases.append((*vectors,n,rng.uniform(-1,1)*scale))
    # Large cancellation exposes the original double staging of plane offset.
    for _ in range(1000):
        v=tuple(rng.uniform(-1e15,1e15) for _ in range(3))
        n=tuple(rng.uniform(-1e10,1e10) for _ in range(3))
        cases.append((v,tuple(-x for x in v),v,n,0.))
    accepted=0
    for start,end,v,n,radius in cases:
        arrays=[vector(*a) for a in (start,end,v,n)];radius=c.c_float(radius).value
        uc.mem_write(base+0x14,bytes(arrays[0]));uc.mem_write(base+0x20,bytes(arrays[1]))
        uc.mem_write(base+0x48,struct.pack('<f',radius));uc.mem_write(vertex,bytes(arrays[2]));uc.mem_write(normal,bytes(arrays[3]))
        uc.mem_write(stack,struct.pack('<9I',stop,base,actor,0,vertex,0,0,0,normal))
        uc.reg_write(UC_X86_REG_ESP,stack);captured.clear()
        uc.emu_start(0x428140,stop,timeout=100_000,count=1000)
        eip=uc.reg_read(UC_X86_REG_EIP)
        if eip not in (stop,0x427b90):raise ValueError('Original exceeded bound')
        result=(c.c_float*2)(17,19)
        status=native.messiah_collision_plane_gate(*arrays,radius,result)
        if captured:
            accepted+=1
            if status!=1 or bytes(result)!=captured[0]:
                raise ValueError(f'Forwarded-distance mismatch: {status}, {list(result)}, {struct.unpack("<2f",captured[0])}, inputs={list(map(list,arrays))}, radius={radius}')
        elif uc.reg_read(UC_X86_REG_EAX)!=0 or status!=0 or list(result)!=[17,19]:
            raise ValueError('Plane rejection mismatch')
    return {'result':'PASS','cases':len(cases),'passed_plane_gate':accepted,
            'scope':'Original plane gate and exact forwarded float distances. Hook stops before polygon containment; no contact or gameplay proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
