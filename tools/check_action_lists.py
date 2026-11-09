"""Compare CMP action membership with the original VActionList machine code."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from cmp import read_cmp

class Action(c.Structure):
    _fields_=[('record_offset',c.c_size_t),('members_offset',c.c_size_t),
              ('member_count',c.c_uint32),('class_mask',c.c_uint32),('id',c.c_uint16),('type',c.c_uint8)]

def check(executable,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_EBP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;cache=base+0x10000;actor=base+0x60000;ai=actor+4096;stack=actor+8192;members=base+0x80000
    uc.mem_map(base,0x200000);uc.mem_write(0x5d259c,struct.pack('<I',cache));uc.mem_write(actor+0x258,struct.pack('<I',ai))
    data=cmp_path.read_bytes();layout=read_cmp(data)
    section=next(s for s in layout['sections'] if s['section']=='header_4_records')
    offset=section['offset'];records=[];by_id={}
    for i in range(layout['header'][4]):
        start=offset;record=bytearray(data[offset:offset+52]);offset+=52+(36 if struct.unpack_from('<I',record,44)[0] else 0)
        for j in range(struct.unpack_from('<I',record,32)[0]):offset+=28+struct.unpack_from('<I',data,offset)[0]
        n=struct.unpack_from('<I',record,40)[0];values=list(struct.unpack_from('<'+'H'*n,data,offset))
        ident=struct.unpack_from('<H',record)[0];mask=struct.unpack_from('<I',record,8)[0];address=base+i*52
        records.append((start,offset,n,mask,ident,record[2],values,address));by_id.setdefault(ident,records[-1])
        struct.pack_into('<I',record,40,members if n else 0);struct.pack_into('<I',record,48,address+52 if i+1<layout['header'][4] else 0)
        uc.mem_write(address,bytes(record));uc.mem_write(members,data[offset:offset+n*2]);members+=n*2;offset+=n*2
    for ident,row in by_id.items():uc.mem_write(cache+ident*4,struct.pack('<I',row[-1]))
    uc.mem_write(0x5d25a4,struct.pack('<I',base))
    lib=c.CDLL(str(library.resolve()));index=lib.messiah_cmp_actions
    index.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Action),c.c_size_t,c.POINTER(c.c_size_t)]
    match=lib.messiah_cmp_action_match;match.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Action),c.c_size_t,c.c_uint16,c.c_uint16,c.c_uint32,c.POINTER(c.c_int32)]
    source=c.create_string_buffer(data);count=c.c_size_t();actions=(Action*len(records))()
    if index(source,len(data),actions,len(actions),c.byref(count)) or count.value!=len(records):raise ValueError('Index failed')
    for a,row in zip(actions,records):
        if tuple(getattr(a,name) for name,_ in Action._fields_)!=row[:6]:raise ValueError('Index mismatch')
    rng=random.Random(59);comparisons=hits=0;empty_lists=[]
    for row in records:
        _,_,n,_,ident,kind,values,address=row
        if kind==255 and not n:
            out=c.c_int32(-9)
            if match(source,len(data),actions,len(actions),ident,0,0,c.byref(out))!=-1 or out.value!=-9:raise ValueError("Unsafe empty list accepted")
            empty_lists.append(ident);continue
        candidates={0,32767,32768,65534,65535,rng.randrange(65536)}
        active=values[:values.index(65535)] if 65535 in values else values
        if kind==255:
            for child in active:
                child_values=by_id[child][6];candidates.update(child_values[:child_values.index(65535)])
        else:candidates.update(active)
        for current in sorted(candidates):
            for cls in (0,0xffffffff,rng.getrandbits(32)):
                uc.mem_write(actor+0x182,struct.pack('<H',current));uc.mem_write(ai+0x160,struct.pack('<I',cls))
                uc.mem_write(stack+0x1ac,struct.pack('<I',ident))
                for reg,value in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EAX,address),(UC_X86_REG_EBX,0),(UC_X86_REG_EBP,actor)):uc.reg_write(reg,value)
                try:uc.emu_start(0x44eb29,0x44fad8,timeout=100000,count=50000)
                except Exception as e:raise ValueError(f'Original id={ident} current={current} class={cls:x} pc={uc.reg_read(UC_X86_REG_EIP):x}') from e
                if uc.reg_read(UC_X86_REG_EIP)!=0x44fad8:raise ValueError('Original bound')
                expected=uc.reg_read(UC_X86_REG_EBX);actual=c.c_int32(-9)
                status=match(source,len(data),actions,len(actions),ident,current,cls,c.byref(actual))
                if status or actual.value!=expected:raise ValueError(f'Mismatch id={ident} current={current} class={cls:x}: {status}/{actual.value}/{expected}')
                comparisons+=1;hits+=bool(expected)
    return dict(result='PASS',actions=len(records),comparisons=comparisons,hits=hits,empty_outer_lists_rejected=empty_lists,
                scope='Original 44eb29 membership stage plus unmodified 440680 lookup, real relocated action lists and explicit actor snapshots. Does not verify operand resolution, actor initialization, animation playback or gameplay.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.cmp,a.library),indent=2))
