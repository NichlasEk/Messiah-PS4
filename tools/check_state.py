"""Compare type8 State operands, state mutation and counter reset with original."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_scalar_runtime import Scope
from check_actor_queries import Instance

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;linked=base+16384;frame=base+49152
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(actor+0x268,struct.pack('<I',linked));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    lib=c.CDLL(str(library.resolve()));decode=lib.messiah_script_state_decode
    decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint16),c.POINTER(c.c_uint32),c.POINTER(c.c_uint32)]
    mutate=lib.messiah_actor_state;mutate.argtypes=[c.POINTER(Instance),c.POINTER(c.c_uint32),c.c_uint16,c.c_uint32,c.c_uint32]
    rng=random.Random(8);modes=(8,36,38,39,44,0,65535);cases=6300
    for case in range(cases):
        mode=modes[case%7];first_flag=(0,1,16)[(case//7)%3];second_flag=(0,4,64)[(case//21)%3];flags=first_flag|second_flag
        operands=[0 if first_flag else rng.randrange(-2147483648,2147483648),1 if second_flag else rng.randrange(-2147483648,2147483648)]
        tables=[]
        for table in range(2):
            entries=b''
            for entry in range(2):
                bits=(0,0x80000000,0x4f000000,0xcf000000,0x7f800000,0x7fc00000,rng.getrandbits(32))[(case+table+entry)%7]
                entries+=struct.pack('<HBBI',0,(0,1,4)[(case//63+entry+table)%3],0,bits)
            tables.append(entries)
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);scope=Scope(c.addressof(lb),c.addressof(gb),None,2,2,0)
        op=bytearray(32);op[0]=8;op[1]=flags;struct.pack_into('<H',op,2,mode);struct.pack_into('<i',op,4,operands[0]);struct.pack_into('<i',op,12,operands[1])
        initial=rng.getrandbits(32);linked_initial=rng.getrandbits(32);counter=rng.randrange(65536);active=rng.getrandbits(32)
        for offset,fmt,value in ((0x194,'I',initial),(0x214,'H',counter),(0x190,'I',active)):uc.mem_write(actor+offset,struct.pack('<'+fmt,value))
        uc.mem_write(linked+0x194,struct.pack('<I',linked_initial));uc.mem_write(base,bytes(op));uc.mem_write(local,tables[0]);uc.mem_write(glob,tables[1])
        uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',base))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192)
        uc.emu_start(0x458f00,0x458f90,timeout=1000000,count=5000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x458f90:raise ValueError('First operand bound')
        primary=struct.unpack('<I',uc.mem_read(frame-0xdf0,4))[0]
        uc.emu_start(0x458f90,0x45ea56,timeout=1000000,count=5000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56:raise ValueError('Mutation bound')
        secondary=struct.unpack('<I',uc.mem_read(frame-0xdf0,4))[0] if mode==39 else 0
        output_mode=c.c_uint16();mask=c.c_uint32();replacement=c.c_uint32();source=c.create_string_buffer(bytes(op))
        if decode(source,32,c.byref(scope),c.byref(output_mode),c.byref(mask),c.byref(replacement)):raise ValueError('Native decode')
        if (output_mode.value,mask.value,replacement.value)!=(mode,primary,secondary):raise ValueError(f'Operands mismatch {case}')
        state=Instance();state.state=initial;state.field214=counter;state.active_time=active;link=c.c_uint32(linked_initial)
        if mutate(c.byref(state),c.byref(link),output_mode,mask,replacement):raise ValueError('Native mutate')
        expected=struct.unpack('<I',uc.mem_read(actor+0x194,4))[0]
        if state.state!=expected or state.field214!=struct.unpack('<H',uc.mem_read(actor+0x214,2))[0]:raise ValueError(f'State/counter mismatch {case}')
        if state.active_time!=active or struct.unpack('<I',uc.mem_read(actor+0x190,4))[0]!=active or link.value!=linked_initial:raise ValueError('Unrelated state changed')
    return dict(result='PASS',cases=cases,modes=list(modes),scope='Original458f00 through45ea56, scalar resolver and both operands, counter reset and linked-state merge; no hooks. Not a complete actor update or gameplay.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
