"""Compare animation selection and shared PRNG against original 440910/439d30."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_action_animations import Group
class Random(c.Structure):
    _fields_=[('words',c.c_uint32*3)]

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;action=actor+4096;groups=actor+8192;stack=actor+60000;stop=actor+65000
    u.mem_map(actor,65536)
    # Miss diagnostic only. Group selection and PRNG execute original code.
    u.mem_write(0x424170,b'\xc3')
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_animation_random_next.argtypes=[c.POINTER(Random)];lib.messiah_animation_random_next.restype=c.c_uint32
    lib.messiah_action_animation_select.argtypes=[c.POINTER(Group),c.c_size_t,c.POINTER(Random),c.c_uint32,c.c_uint32,c.POINTER(c.c_size_t),c.POINTER(c.c_uint8)]
    rng=random.Random(0x439d30);state=Random((c.c_uint32*3)(1,2,3));u.mem_write(0x4f70dc,bytes(state))
    for n in range(8192):
        if n%64==0:
            words=[rng.getrandbits(32) for _ in range(3)] if n else [0xffffffff]*3
            state=Random((c.c_uint32*3)(*words));u.mem_write(0x4f70dc,bytes(state))
        u.mem_write(stack,struct.pack('<I',stop));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x439d30,stop,count=100)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert lib.messiah_animation_random_next(c.byref(state))==u.reg_read(UC_X86_REG_EAX)
        assert bytes(state)==bytes(u.mem_read(0x4f70dc,12))
    hits=misses=empty=0
    for case in range(4096):
        count=(0,1,3,7,256,257)[case%6];native=(Group*count)()
        cls=rng.getrandbits(32);flags=rng.getrandbits(32)
        mode=case%5
        for n in range(count):
            threshold=rng.randrange(256)
            cf=rng.choice([0xffffffff,cls,cls&rng.getrandbits(32),rng.getrandbits(32)])
            ff=rng.choice([0xffffffff,flags,flags&rng.getrandbits(32),rng.getrandbits(32)])
            if mode==0: cf=0;ff=0;threshold=255
            if mode==1: cf=(~cls)&0xffffffff;ff=(~flags)&0xffffffff
            native[n].threshold=threshold;native[n].class_filter=cf;native[n].flag_filter=ff
            u.mem_write(groups+n*28,struct.pack('<IB3xIIII',0,threshold,0,cf,ff,0)+struct.pack('<I',groups+(n+1)*28 if n+1<count else 0))
        u.mem_write(action+36,struct.pack('<I',groups if count else 0))
        state=Random((c.c_uint32*3)(*(rng.getrandbits(32) for _ in range(3))));u.mem_write(0x4f70dc,bytes(state))
        ordinal=c.c_uint8(rng.randrange(256));u.mem_write(actor+0x16c,bytes(ordinal));selected=c.c_size_t(123)
        u.mem_write(stack,struct.pack('<IIIII',stop,actor,action,cls,flags));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x440910,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        ptr=u.reg_read(UC_X86_REG_EAX);expected=(ptr-groups)//28 if ptr else c.c_size_t(-1).value
        assert not lib.messiah_action_animation_select(native,count,c.byref(state),cls,flags,c.byref(selected),c.byref(ordinal))
        assert selected.value==expected and ordinal.value==u.mem_read(actor+0x16c,1)[0]
        assert bytes(state)==bytes(u.mem_read(0x4f70dc,12))
        if not count:empty+=1
        elif ptr:hits+=1
        else:misses+=1
    return dict(result='PASS',prng_comparisons=8192,selection_comparisons=4096,hits=hits,misses=misses,empty=empty,
        scope='Original PRNG and full selection, only missing-group logger replaced; explicit state snapshots, not boot/input scheduling.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
