"""Compare native face containment with full original 0x427b90 execution."""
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
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;obj=base+4096;meta=obj+256;verts=base+8192;normal=verts+128;stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    native=c.CDLL(str(library.resolve()));vector=c.c_float*3;polygon=vector*4
    native.messiah_collision_contains.argtypes=[c.POINTER(vector),c.c_uint,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_double)]
    rng=random.Random(42772);cases=[]
    for corners in (3,4):
        for sign in (-1,1):
            vertices=((0,0,0),(2,0,0),(2,2,0),(0,2,0)) if corners==4 else ((0,0,0),(2,0,0),(0,2,0),(0,0,0))
            for x in (-1,-.045,0,.5,1,2,2.045,3):
                for y in (-1,0,.5,1,2,3):cases.append((vertices,corners,(0,0,sign),(x,y,0)))
    # Arbitrarily oriented parallelograms/triangles and both normal directions.
    for _ in range(4000):
        origin=[rng.uniform(-100,100) for _ in range(3)]
        a=[rng.uniform(-10,10) for _ in range(3)];b=[rng.uniform(-10,10) for _ in range(3)]
        corners=rng.choice((3,4));n=[a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3] for i in range(3)]
        sign=rng.choice((-1,1));length=sum(v*v for v in n)**.5;n=[sign*v/length for v in n]
        vertices=[origin,[origin[i]+a[i] for i in range(3)],[origin[i]+(a[i] if corners==4 else 0)+b[i] for i in range(3)],[origin[i]+b[i] for i in range(3)]]
        u,v=rng.uniform(-.5,1.5),rng.uniform(-.5,1.5)
        point=[origin[i]+u*a[i]+v*b[i] for i in range(3)]
        cases.append((vertices,corners,n,point))
    for corners in (3,4):
        cases.append(([(0,0,0)]*4,corners,(0,0,0),(20,-10,3)))
        cases.append(([(0,0,0),(0,0,0),(2,2,0),(0,2,0)],corners,(0,0,-1),(20,-10,3)))
    accepted=0
    for vertices,corners,n,point in cases:
        vertices=polygon(*(vector(*v) for v in vertices));n=vector(*n);point=vector(*point)
        uc.mem_write(base,b'\0'*256);uc.mem_write(base+4,struct.pack('<2f',1,0));uc.mem_write(base+0x14,bytes(point))
        # Scale/radius zero makes candidate exactly the requested point;
        # distances 1,-1 give fraction 0.5. No hooks or substituted returns.
        uc.mem_write(meta,b'\0'*68);uc.mem_write(meta+6,struct.pack('<H',65535 if corners==3 else 3))
        uc.mem_write(verts,bytes(vertices));uc.mem_write(normal,bytes(n))
        uc.mem_write(stack,struct.pack('<II2f8I',stop,base,1,-1,obj,meta,verts,verts,verts+12,verts+24,verts+36,normal))
        uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x427b90,stop,timeout=100_000,count=10000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        expected=uc.reg_read(UC_X86_REG_EAX);edges=(c.c_double*4)(17,19,23,29)
        status=native.messiah_collision_contains(vertices,corners,n,point,edges)
        if status!=expected:raise ValueError(f'Containment mismatch status={status}/{expected}, vertices={list(map(list,vertices))}, point={list(point)}, normal={list(n)}')
        if status:
            accepted+=1
            expected_edges=bytes(uc.mem_read(0x5b6838,corners*4))
            if struct.pack('<'+'f'*corners,*edges[:corners])!=expected_edges:raise ValueError('Stored edge value mismatch')
            if struct.unpack('<f',uc.mem_read(base+4,4))[0]!=.5:raise ValueError('Original fraction update missing')
        elif list(edges)!=[17,19,23,29]:raise ValueError('Rejected output changed')
    return {'result':'PASS','cases':len(cases),'accepted_faces':accepted,'scope':'Full original face routine on synthetic polygons, candidate fixed to requested point. Containment and stored edge values compared; native actor/global writeback not implemented.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
