"""Verify original property transfer, signed material lookup and contact filter."""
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
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;table=base+4096;source=base+8192;query=base+12288;stack=base+32768
    uc.mem_map(base,65536);uc.mem_write(0x714518,struct.pack('<I',table))
    def boundary(machine,address,size,context):machine.emu_stop()
    uc.hook_add(UC_HOOK_CODE,boundary,begin=0x429560,end=0x429560)
    uc.hook_add(UC_HOOK_CODE,boundary,begin=0x4295bb,end=0x4295bb)
    native=c.CDLL(str(library.resolve()));native.messiah_collision_material_allows.argtypes=[c.c_uint16,c.c_int32,c.c_uint8]
    rng=random.Random(471910);flags=[0,1,2,3,65535]+[rng.randrange(65536) for _ in range(1000)];comparisons=0
    for flag in flags:
        index=rng.randrange(64)
        descriptor=bytearray(56);struct.pack_into('<H',descriptor,30,flag);struct.pack_into('<h',descriptor,52,index)
        uc.mem_write(source,bytes(descriptor));uc.mem_write(stack,struct.pack('<II',0,source));uc.reg_write(UC_X86_REG_ESP,stack)
        # Execute the actual runtime-material initialization prefix through the
        # +0x28 property write, before unrelated texture/resource initialization.
        uc.emu_start(0x471910,0x47199b,timeout=100_000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x47199b:raise ValueError('Material initialization exceeded bound')
        if struct.unpack('<H',uc.mem_read(table+index*50+40,2))[0]!=flag:raise ValueError('Property transfer mismatch')
        for kind in (0,1,-1):
            for mode in (0,1,255):
                uc.mem_write(query,struct.pack('<i',kind));uc.mem_write(stack+0x100,struct.pack('<I',query));uc.mem_write(stack+0x10c,bytes([mode]))
                uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EBP,index)
                # Includes the real 0x4895d0 lookup call; stops at either
                # pre-contact acceptance or next-candidate rejection boundary.
                uc.emu_start(0x42952f,0,timeout=100_000,count=1000)
                eip=uc.reg_read(UC_X86_REG_EIP)
                if eip not in (0x429560,0x4295bb):raise ValueError('Material filter exceeded bound')
                if native.messiah_collision_material_allows(flag,kind,mode)!=(eip==0x429560):raise ValueError('Filter mismatch')
                comparisons+=1
    return {'result':'PASS','property_transfer_cases':len(flags),'filter_cases':comparisons,
        'scope':'Original material initialization prefix, actual runtime lookup and pre-contact filter. Runtime name remapping/script mutation and full scene collision not tested.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
