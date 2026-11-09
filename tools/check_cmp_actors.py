"""Compare CMP actor/header selection against original linked-list lookups."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from cmp import read_cmp

class Actor(c.Structure):
    _fields_=[('descriptor_offset',c.c_size_t),('program_ordinal',c.c_size_t),
              ('header_offset',c.c_size_t),('header_payload_size',c.c_size_t),
              ('header_id',c.c_uint16),('field8',c.c_uint16),('field10',c.c_uint16),('actor_id',c.c_int16)]

def check(executable,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EAX,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+0xf0000;stop=stack+4096
    uc.mem_map(base,0x100000)
    data=cmp_path.read_bytes();programs=[]
    layout=read_cmp(data,event_visitor=lambda k,o,n,count:programs.append((o,n)) if k==1 else None)
    sections={s['section']:s for s in layout['sections']}
    headers=[];offset=sections['header_3_records']['offset']
    for i in range(layout['header'][3]):
        headers.append(offset);offset+=542+struct.unpack_from('<I',data,offset)[0]
    actors=[];offset=sections['header_5_programs']['offset']
    for i in range(layout['header'][5]):
        actors.append(offset);offset=sum(programs[i])
    for offsets,stride,link,start,glob in ((actors,32,24,base,0x5d25a8),(headers,544,538,base+0x10000,0x5d25ac)):
        uc.mem_write(glob,struct.pack('<I',start if offsets else 0))
        for i,o in enumerate(offsets):
            record=bytearray(data[o:o+link+4]);struct.pack_into('<I',record,link,start+(i+1)*stride if i+1<len(offsets) else 0)
            uc.mem_write(start+i*stride,bytes(record))
    def original(entry,id):
        uc.mem_write(stack,struct.pack('<II',stop,id&0xffffffff));uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(entry,stop,timeout=1000000,count=10000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Execution bound')
        return uc.reg_read(UC_X86_REG_EAX)
    fn=c.CDLL(str(library.resolve())).messiah_cmp_find_actor
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(Actor)]
    source=c.create_string_buffer(data);hits=0;bob=None
    ids=[struct.unpack_from('<h',data,o+6)[0] for o in actors]+[-32769,-32768,-1,0,32767,32768,65535,65536]
    for id in ids:
        address=original(0x440650,id);out=Actor();before=bytes(out)
        header=0
        if address:
            index=(address-base)//32;o=actors[index]
            hid=struct.unpack_from('<H',data,o+4)[0];header=original(0x440610,hid)
        status=fn(source,len(data),id,c.byref(out))
        if not header:
            if status!=-1 or bytes(out)!=before:raise ValueError('Missing lookup mutated output')
            continue
        h=headers[(header-base-0x10000)//544]
        if status or (out.descriptor_offset,out.program_ordinal,out.header_offset,out.header_payload_size)!=(o,index,h,struct.unpack_from('<I',data,h)[0]):raise ValueError('Selection mismatch')
        if (out.header_id,out.actor_id,out.field8,out.field10)!=struct.unpack_from('<HhHH',data,o+4):raise ValueError('Field mismatch')
        hits+=1
        if id==1439:bob=dict(actor_id=id,program_ordinal=index,header_id=out.header_id,field8=out.field8,field10=out.field10)
    return dict(result='PASS',cases=len(ids),resolved=hits,actors=len(actors),headers=len(headers),bob=bob,
                scope='Original 440650 signed actor ID and 440610 unsigned header ID list lookup; native serialized selection and raw fields. No actor construction or gameplay.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.cmp,a.library),indent=2))
