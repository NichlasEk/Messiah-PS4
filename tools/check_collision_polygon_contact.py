"""Compare original face/boundary caller and real material association writes."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from check_collision_face import Sweep,Face,synthetic_cases

class Association(c.Structure):
    _fields_=[('material',c.c_uint32),('object',c.c_uint32),('owner',c.c_uint32)]


def compare(executable,library,point=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;obj=base+4096;table=base+16384;frame=base+32768
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    uc.mem_write(0x714518,struct.pack('<I',table))
    vector=c.c_float*3
    fn=c.CDLL(str(library.resolve())).messiah_collision_polygon_contact
    fn.argtypes=[c.POINTER(Sweep),c.POINTER(Face),c.POINTER(Association),c.POINTER(Association),c.c_int,c.c_uint8,c.POINTER(c.c_uint8),c.POINTER(vector),c.c_uint,c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.c_float]
    stats=dict(cases=0,hits=0,face_final=0,boundary_final=0,mode_zero=0)
    for case,(vertices,n,source,metadata,special) in enumerate(synthetic_cases()):
        corners=3 if metadata[6]==255 and metadata[7]==255 else 4
        for i in range(3):metadata[2*i]=i;metadata[2*i+1]=0
        mode=0 if point or case%3==0 else 1
        if point:source.radius=0
        start,end=source.start,source.end;delta=[end[i]-start[i] for i in range(3)]
        scale=sum(x*x for x in delta)**.5;direction=vector(*(x/scale for x in delta))
        center=vector(*((start[i]+end[i])/2 for i in range(3)));radius=c.c_float(scale/2+source.radius).value
        response_scale=scale if case%4 else scale*.3
        sweep=Sweep(start,end,direction,source.radius,scale,source.lower,source.upper,9,vector(7,8,9))
        face=Face(7,11,19,(c.c_float*4)(23,29,31,37),(c.c_uint8*68)(*([0xa5]*68)))
        association=Association(11,13,17);candidate=Association(table+100,obj,0x12345678)
        query=bytearray([0xa5]*256)
        struct.pack_into('<ffI',query,4,sweep.upper,sweep.lower,sweep.response_marker)
        for offset,v in ((0x14,start),(0x20,end),(0x2c,direction),(0x4c,center),(0x64,sweep.normal)):
            struct.pack_into('<3f',query,offset,*v)
        struct.pack_into('<f',query,0x38,sweep.scale);struct.pack_into('<f',query,0x48,sweep.radius)
        struct.pack_into('<fI',query,0x58,radius,association.material)
        struct.pack_into('<II',query,0x94,association.object,association.owner)
        uc.emu_start(base+60000,base+60002,count=1)
        uc.mem_write(base,bytes(query));uc.mem_write(obj,bytes(248));uc.mem_write(obj+0xe4,struct.pack('<I',int(special)));uc.mem_write(obj+0xdc,struct.pack('<I',obj+512))
        uc.mem_write(frame+0x20,bytes(metadata));uc.mem_write(frame+0x70,bytes(vertices[0]));uc.mem_write(frame+0x7c,bytes(vertices[1]))
        uc.mem_write(frame+0x88,bytes(vertices[2]));uc.mem_write(frame+0xac,bytes(vertices[3]));uc.mem_write(frame+0x94,bytes(n))
        uc.mem_write(frame+0x100,struct.pack('<II',base,candidate.owner));uc.mem_write(frame+0xcc,struct.pack('<I',obj))
        uc.mem_write(frame+0x10c,bytes([mode]));uc.mem_write(0x5b1968,struct.pack('<f',response_scale))
        uc.mem_write(0x5b67ec,struct.pack('<I',face.object)+bytes(face.metadata)+struct.pack('<I4fI',face.corners,*face.edges,face.special_object))
        uc.reg_write(UC_X86_REG_ESP,frame);uc.reg_write(UC_X86_REG_EBP,2)
        uc.emu_start(0x42965b,0x4295bb,timeout=1_000_000,count=30000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x4295bb:raise ValueError('Execution bound')
        after=bytes(uc.mem_read(base,256));hit=struct.unpack_from('<I',after,0x5c)[0]==candidate.material
        result=fn(c.byref(sweep),c.byref(face),c.byref(association),c.byref(candidate),special,mode,metadata,vertices,corners,n,center,radius,response_scale)
        if result!=int(hit):raise ValueError(f'Hit mismatch {case}')
        struct.pack_into('<ffI',query,4,sweep.upper,sweep.lower,sweep.response_marker);struct.pack_into('<3f',query,0x64,*sweep.normal)
        struct.pack_into('<I',query,0x5c,association.material);struct.pack_into('<II',query,0x94,association.object,association.owner)
        if bytes(query)!=after:raise ValueError(f'Query/association mismatch {case}')
        contact=struct.pack('<I',face.object)+bytes(face.metadata)+struct.pack('<I4fI',face.corners,*face.edges,face.special_object)
        if contact!=bytes(uc.mem_read(0x5b67ec,96)):raise ValueError(f'Face state mismatch {case}')
        stats['cases']+=1;stats['hits']+=hit;stats['mode_zero']+=mode==0
        if hit:stats['boundary_final' if sweep.response_marker else 'face_final']+=1
    return dict(result='PASS',**stats,point=point,scope='Original contact caller 0x42965b through association writes, real face/boundary routines and real material lookup. After material filtering, prepared polygons; no scene traversal or response.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    p.add_argument('--point',action='store_true')
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library,a.point),indent=2))
