"""Compare bounded native sound variant selection to original48ab1f selection.

Supplies explicit actor-class snapshot and RNG draw; excludes delay, loading,
voice allocation and playback. Corpus uses root descriptors, not linked variants.
"""
import argparse
import ctypes as c
import hashlib
import json
import math
import random
import struct
from pathlib import Path

def check(exe,cmp,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EAX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_FPCW
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();base=pe.OPTIONAL_HEADER.ImageBase
    u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(base,(len(image)+4095)&~4095);u.mem_write(base,image)
    arena=0x10000000;u.mem_map(arena,0x20000);actor=arena;frame=arena+0x10000;stack=arena+0x18000
    sound_base=0x717c78
    coefficient=struct.unpack_from('<f',image,0x80fe50-base)[0]
    rng=random.Random(0x48ab1f)
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    def hook(uc,address,size,context):
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_EAX,draw if address==0x439d30 else actor_class)
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    for address in (0x439d30,0x440a10):u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_sound_select
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.c_uint32,c.c_int32,c.c_uint32,c.c_int32,c.c_size_t,c.POINTER(c.c_size_t)]
    b=cmp.read_bytes();count=struct.unpack_from('<I',b)[0];corpus=b[44:44+count*264]
    roots=[i for i in range(count) if corpus[i*264] and corpus[i*264+124]]
    comparisons=0
    for case in range(8192):
        synthetic=case%2==0
        if synthetic:
            table=bytearray(264*5);root=0
            for i in range(5):
                struct.pack_into('<I',table,i*264+140,100+i)
                struct.pack_into('<I',table,i*264+212,0xffffffff)
                table[i*264+125]=[25,25,50,75,100][i]
            struct.pack_into('<I',table,208,1)
            table[122]=rng.randrange(2)
            # Exercise class skip from root into its linked range.
            if case%8==0:struct.pack_into('<I',table,212,0x2000)
            records=bytes(table);n=5
        else:records=corpus;n=count;root=rng.choice(roots)
        u.mem_write(sound_base,records)
        draw=rng.randrange(32768);actor_class=rng.choice([0,0x2000,0x4000,0x6000,0xffffffff,16,8192|16])
        mode=rng.choice([0,1,2,3]);present=rng.randrange(2)
        resolved_class=(actor_class if actor_class else 0xffffffff) if present else 0xffffffff
        percent=math.trunc(draw*coefficient)
        previous=rng.choice([0xffffffff,struct.unpack_from('<I',records,root*264+140)[0]])
        if synthetic:previous=rng.choice([100,101,102,103,104,0xffffffff])
        put(actor+0x258,'I',0);put(frame-0x10,'I',actor if present else 0)
        put(frame-0x18,'I',sound_base+root*264);put(sound_base+root*264+136,'I',previous)
        put(0x715384,'I',mode)
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_FPCW,0x37f)
        u.reg_write(UC_X86_REG_ESI,sound_base+root*264);u.reg_write(UC_X86_REG_EDI,root*264)
        native_table=c.create_string_buffer(records);out=c.c_size_t(99999)
        status=fn(native_table,n,root,resolved_class,percent,previous,mode,10000,c.byref(out))
        if status:
            # Native rejects paths with no bounded match instead of following
            # unsafe original table reads. These are not counted as matches.
            continue
        u.emu_start(0x48ab1f,0x48a6da,count=30000)
        assert u.reg_read(UC_X86_REG_EIP)==0x48a6da
        pointer=u.reg_read(UC_X86_REG_ESI);expected=(pointer-sound_base)//264
        assert pointer==sound_base+expected*264 and out.value==expected,(case,root,status,out.value,expected,mode,previous,percent)
        comparisons+=1
    assert comparisons>=8000,comparisons
    return {'result':'PASS','comparisons':comparisons,'attempted':8192,
            'scope':'Original variant-selection branch with RNG/class hooks, corpus plus synthetic linked groups; explicit bounded failures excluded. No delay/voice/playback proof.'}

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path);parser.add_argument('cmp',type=Path);parser.add_argument('library',type=Path)
    a=parser.parse_args();print(json.dumps(check(a.exe,a.cmp,a.library),indent=2))
