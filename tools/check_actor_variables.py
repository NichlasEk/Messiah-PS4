"""Compare owned actor variable copies with the original constructor loop."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from cmp import read_cmp

class Variables(c.Structure):
    _fields_=[('data',c.c_void_p),('capacity',c.c_size_t),('count',c.c_size_t),('size',c.c_size_t)]

def check(executable,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EDI,UC_X86_REG_ESI
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;dest=base+0x10000;vectors=base+0x20000;descriptor=base+0x30000;stack=base+0x40000;allocator=base+0x50000
    uc.mem_map(base,0x60000);uc.mem_write(0x4fda64,struct.pack('<I',allocator));uc.mem_write(allocator,b'\xc3')
    allocated=[]
    def allocate(uc,address,size,user):
        esp=uc.reg_read(UC_X86_REG_ESP)
        if struct.unpack('<I',uc.mem_read(esp+4,4))[0]!=12:raise ValueError('Unexpected allocation')
        address=vectors+len(allocated)*12;allocated.append(address);uc.reg_write(UC_X86_REG_EAX,address)
    uc.hook_add(UC_HOOK_CODE,allocate,begin=allocator,end=allocator)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_variables_from_cmp
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Variables)]
    data=cmp_path.read_bytes();programs=[]
    layout=read_cmp(data,event_visitor=lambda k,o,n,count:programs.append((o,n)) if k==1 else None)
    offset=next(s['offset'] for s in layout['sections'] if s['section']=='header_5_programs')
    source=c.create_string_buffer(data);total=vector_count=0
    for ordinal in range(layout['header'][5]):
        count=struct.unpack_from('<H',data,offset+14)[0];start=offset+28;end=programs[ordinal][0]
        state=Variables();status=fn(source,len(data),ordinal,c.byref(state))
        if status!=(-2 if end>start else 0) or state.count!=count or state.size!=end-start:raise ValueError('Capacity mismatch')
        output=c.create_string_buffer(state.size);state.data=c.addressof(output);state.capacity=state.size
        if fn(source,len(data),ordinal,c.byref(state)):raise ValueError('Native copy failed')
        expected=bytearray(data[start:end]);at=count*8;allocated.clear()
        table=bytearray(expected[:count*8])
        for i in range(count):
            if table[i*8+2] in (2,5):
                struct.pack_into('<I',table,i*8+4,base+at);at+=12
        if count:
            uc.mem_write(base,bytes(table)+bytes(expected[count*8:]));uc.mem_write(dest,bytes(count*8))
            uc.mem_write(descriptor,bytes(data[offset:offset+28]))
            for reg,val in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,base),(UC_X86_REG_EBX,dest),(UC_X86_REG_EDI,descriptor),(UC_X86_REG_ESI,0)):uc.reg_write(reg,val)
            uc.emu_start(0x445780,0x4457f8,timeout=1000000,count=100000)
            if uc.reg_read(UC_X86_REG_EIP)!=0x4457f8:raise ValueError('Execution bound')
            expected=bytearray(uc.mem_read(dest,count*8))
            for i in range(count):
                if expected[i*8+2] in (2,5):
                    pointer=struct.unpack_from('<I',expected,i*8+4)[0]
                    struct.pack_into('<I',expected,i*8+4,len(expected));expected.extend(uc.mem_read(pointer,12))
        if bytes(output)[:state.size]!=bytes(expected):raise ValueError(f'Copy mismatch {ordinal}')
        total+=count;vector_count+=len(allocated);offset=sum(programs[ordinal])
    return dict(result='PASS',actors=layout['header'][5],variables=total,vectors=vector_count,
                scope='Original 445780..4457f8 constructor copy loop; allocator replaced with bounded storage. Pointer values normalized to owned offsets. No script execution.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.cmp,a.library),indent=2))
