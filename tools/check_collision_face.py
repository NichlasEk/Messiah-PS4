"""Compare complete original moving face path and all mapped state writes."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


class Sweep(c.Structure):
    _fields_=[('start',c.c_float*3),('end',c.c_float*3),('direction',c.c_float*3),
        ('radius',c.c_float),('scale',c.c_float),('lower',c.c_float),('upper',c.c_float),
        ('response_marker',c.c_uint32),('normal',c.c_float*3)]
class Face(c.Structure):
    _fields_=[('object',c.c_uint32),('special_object',c.c_uint32),('corners',c.c_uint32),
              ('edges',c.c_float*4),('metadata',c.c_uint8*68)]


def synthetic_cases():
    vector=c.c_float*3;polygon=vector*4
    rng=random.Random(428140)
    for case in range(4000):
        corners=3+case%2;special=case%3==0
        origin=[rng.uniform(-30,30) for _ in range(3)]
        a=[rng.uniform(-5,5) for _ in range(3)];b=[rng.uniform(-5,5) for _ in range(3)]
        n=[a[(i+1)%3]*b[(i+2)%3]-a[(i+2)%3]*b[(i+1)%3] for i in range(3)]
        length=sum(x*x for x in n)**.5;sign=1 if case%7==0 else -1;n=vector(*(sign*x/length for x in n))
        vertices=polygon(vector(*origin),vector(*(origin[i]+a[i] for i in range(3))),
            vector(*(origin[i]+b[i]+(a[i] if corners==4 else 0) for i in range(3))),vector(*(origin[i]+b[i] for i in range(3))))
        u,v=rng.uniform(-.25,1.25),rng.uniform(-.25,1.25)
        p=[origin[i]+u*a[i]+v*b[i] for i in range(3)];height=rng.uniform(2,5)
        start=vector(*(p[i]+height*n[i] for i in range(3)));end=vector(*(p[i]-height*n[i] for i in range(3)))
        if case%5==0:start,end=end,start
        direction=vector(*(end[i]-start[i] for i in range(3)))
        sweep=Sweep(start,end,direction,rng.uniform(0,1),1,0,rng.uniform(.1,1.1),0x12345678,vector(7,8,9))
        metadata=(c.c_uint8*68)(*(rng.randrange(256) for _ in range(68)))
        metadata[6],metadata[7]=(255,255) if corners==3 else (3,0)
        yield vertices,n,sweep,metadata,special


def compare(executable,library,case_inputs=None):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;obj=base+4096;meta=obj+256;descriptor=obj+512;verts=base+8192;normal=verts+128;stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(obj+0xdc,struct.pack('<I',descriptor))
    native=c.CDLL(str(library.resolve()));vector=c.c_float*3;polygon=vector*4
    native.messiah_collision_face.argtypes=[c.POINTER(Sweep),c.POINTER(Face),c.c_uint32,c.c_int,c.POINTER(c.c_uint8),c.POINTER(vector),c.c_uint,c.POINTER(c.c_float)]
    accepted=0;corners_hits={3:0,4:0};count=0
    for case,inputs in enumerate(case_inputs if case_inputs is not None else synthetic_cases()):
        vertices,n,sweep,metadata,special=inputs[:5]
        run_native=inputs[5] if len(inputs)>5 else None
        count+=1
        corners=3 if metadata[6]==255 and metadata[7]==255 else 4
        start=sweep.start;end=sweep.end;direction=sweep.direction
        face=Face(7,11,19,(c.c_float*4)(23,29,31,37),(c.c_uint8*68)(*([0xa5]*68)))
        before=bytearray([0xa5]*256)
        def write(offset,fmt,*values):struct.pack_into(fmt,before,offset,*values)
        write(4,'<ffI',sweep.upper,sweep.lower,sweep.response_marker)
        write(0x14,'<3f',*start);write(0x20,'<3f',*end);write(0x2c,'<3f',*direction)
        write(0x38,'<f',sweep.scale);write(0x48,'<f',sweep.radius);write(0x64,'<3f',*sweep.normal)
        uc.mem_write(base,bytes(before));uc.mem_write(obj+0xe4,struct.pack('<I',1 if special else 0))
        uc.mem_write(meta,bytes(metadata));uc.mem_write(verts,bytes(vertices));uc.mem_write(normal,bytes(n))
        uc.mem_write(0x5b67ec,struct.pack('<I',face.object)+bytes(face.metadata)+struct.pack('<I4fI',face.corners,*face.edges,face.special_object))
        uc.mem_write(stack,struct.pack('<9I',stop,base,obj,meta,verts,verts+12,verts+24,verts+36,normal))
        uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x428140,stop,timeout=100_000,count=10000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        expected=uc.reg_read(UC_X86_REG_EAX)
        status=run_native(obj,sweep,face) if run_native else native.messiah_collision_face(c.byref(sweep),c.byref(face),obj,special,metadata,vertices,corners,n)
        if status!=expected:raise ValueError(f'Hit mismatch case={case}: {status}/{expected}')
        write(4,'<ffI',sweep.upper,sweep.lower,sweep.response_marker);write(0x64,'<3f',*sweep.normal)
        if bytes(before)!=bytes(uc.mem_read(base,256)):raise ValueError(f'Query-state mismatch case={case}')
        actual=struct.pack('<I',face.object)+bytes(face.metadata)+struct.pack('<I4fI',face.corners,*face.edges,face.special_object)
        if actual!=bytes(uc.mem_read(0x5b67ec,96)):raise ValueError(f'Contact-state mismatch case={case}')
        if status:accepted+=1;corners_hits[corners]+=1
    if not count:raise ValueError('No comparison cases')
    return {'result':'PASS','cases':count,'face_hits':accepted,'triangle_hits':corners_hits[3],'quad_hits':corners_hits[4],
        'scope':'Full original 0x428140/0x427b90 versus composed native face path, mapped query/contact state byte-exact. Isolated prepared polygons; full scene filtering, edge/vertex collisions, actor movement and gameplay not covered.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
