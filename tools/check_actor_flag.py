"""Compare ActorFlag/type50 or Direction/type9 operands and state mutations."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_scalar_runtime import Scope
from check_actor_queries import Instance

def check(executable,library,direction=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;frame=base+49152
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    linked=base+16384;field=8 if direction else 0x188
    uc.mem_write(actor+0x268,struct.pack('<I',linked))
    lib=c.CDLL(str(library.resolve()));decode=lib.messiah_script_direction_decode if direction else lib.messiah_script_actor_flag_decode
    decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint16),c.POINTER(c.c_uint32)]
    mutate=lib.messiah_actor_direction if direction else lib.messiah_actor_flag
    mutate.argtypes=([c.POINTER(Instance),c.POINTER(c.c_uint32),c.c_uint16,c.c_uint32] if direction else [c.POINTER(Instance),c.c_uint16,c.c_uint32])
    rng=random.Random(50);modes=(8,36,38,42,43,44,0,65535) if direction else (8,36,38,0,65535);cases=5000
    for case in range(cases):
        flags=(0,1,16)[case%3];integer=rng.randrange(-2147483648,2147483648) if not flags else 0
        if not flags and case%9==0:integer=(-2147483648,2147483647,-1,16777217)[(case//9)%4]
        # Both raw integer descriptors and arbitrary float32 bit patterns,
        # including infinity/NaN and values outside signed integer range.
        value_bits=(0,0x80000000,0x3f000000,0xbf000000,0x4f000000,0xcf000000,0x7f800000,0xff800000,0x7fc00000,rng.getrandbits(32))[case%10]
        entry=struct.pack('<HBBI',0,(0,1,4)[(case//3)%3],0,value_bits)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry);scope=Scope(c.addressof(lb),c.addressof(gb),None,1,1,0)
        op=bytearray(32);op[0]=9 if direction else 50;op[1]=flags;mode=modes[case%len(modes)];struct.pack_into('<H',op,2,mode);struct.pack_into('<i',op,4,integer)
        initial=rng.getrandbits(32);uc.mem_write(actor+field,struct.pack('<I',initial))
        linked_initial=rng.getrandbits(32);uc.mem_write(linked+8,struct.pack('<I',linked_initial))
        uc.mem_write(base,bytes(op));uc.mem_write(local,entry);uc.mem_write(glob,entry)
        uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',base))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192)
        uc.emu_start(0x459080 if direction else 0x45cbc0,0x45ea56,timeout=1000000,count=5000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56:raise ValueError('Original bound')
        expected=struct.unpack('<I',uc.mem_read(actor+field,4))[0]
        expected_mask=struct.unpack('<I',uc.mem_read(frame-0xdf0,4))[0]
        output_mode=c.c_uint16();mask=c.c_uint32();source=c.create_string_buffer(bytes(op));state=Instance();state.actor_flags=initial;state.core.flags=initial
        if decode(source,32,c.byref(scope),c.byref(output_mode),c.byref(mask)):raise ValueError('Native decode')
        if (output_mode.value,mask.value)!=(mode,expected_mask):raise ValueError(f'Operand mismatch {case}: {mask.value:x}/{expected_mask:x}')
        linked_value=c.c_uint32(linked_initial)
        status=mutate(c.byref(state),c.byref(linked_value),output_mode,mask) if direction else mutate(c.byref(state),output_mode,mask)
        actual=state.core.flags if direction else state.actor_flags
        if status or actual!=expected:raise ValueError(f'Mutation mismatch {case}')
        if linked_value.value!=struct.unpack('<I',uc.mem_read(linked+8,4))[0]:raise ValueError(f'Linked field mismatch {case}')
    return dict(result='PASS',cases=cases,modes=list(modes),scope=('Original459080 Direction including linked target mutation' if direction else 'Original45cbc0 ActorFlag')+' operand resolver/conversion and mutation, no hooks. Immediate/local/global snapshots including high-bit/large/nonfinite values; not gameplay.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    p.add_argument('--direction',action='store_true');a=p.parse_args();print(json.dumps(check(a.executable,a.library,a.direction),indent=2))
