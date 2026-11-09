"""Compare native keyboard update and VKey with original successful input stage."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
class Keyboard(c.Structure):
    _fields_=[('mode',c.c_uint8*256),('held',c.c_uint8*256),('active',c.c_uint8*256),('suppressed',c.c_int32),('ready',c.c_uint8)]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;stack=actor+32768;output=actor+4096;stop=actor+61440;uc.mem_map(actor,65536)
    lib=c.CDLL(str(library.resolve()))
    step=lib.messiah_keyboard_step;step.argtypes=[c.POINTER(Keyboard),c.c_void_p]
    query=lib.messiah_keyboard_query;query.argtypes=[c.POINTER(Keyboard),c.c_int32,c.POINTER(c.c_int32)]
    rng=random.Random(21);updates=0;queries=0
    for case in range(1024):
        state=Keyboard();state.ready=1;state.suppressed=rng.choice([-1,-2,0,54,255,256,rng.randrange(256)])
        for field in ('mode','held','active'):
            getattr(state,field)[:]=bytes(rng.choice([0,1,128,255]) for _ in range(256))
        for frame in range(3):
            raw=bytes(rng.getrandbits(8) for _ in range(256));buffer=c.create_string_buffer(raw)
            for address,field in ((0x4fdfa4,'mode'),(0x4fe0a4,'held'),(0x4fe1a4,'active')):
                uc.mem_write(address,bytes(getattr(state,field)))
            uc.mem_write(0x4eab50,struct.pack('<i',state.suppressed))
            uc.mem_write(stack-256,raw);uc.reg_write(UC_X86_REG_EBP,stack)
            uc.reg_write(UC_X86_REG_ESP,stack-512)
            uc.emu_start(0x4119af,0x411a42,count=20000)
            assert uc.reg_read(UC_X86_REG_EIP)==0x411a42
            assert not step(c.byref(state),buffer)
            for address,field in ((0x4fdfa4,'mode'),(0x4fe0a4,'held'),(0x4fe1a4,'active')):
                assert bytes(getattr(state,field))==bytes(uc.mem_read(address,256)),(case,frame,field)
            assert state.suppressed==struct.unpack('<i',uc.mem_read(0x4eab50,4))[0]
            updates+=1
            for index in range(256):
                uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,21,index,output))
                uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x44e1f0,stop,count=1000)
                assert uc.reg_read(UC_X86_REG_EIP)==stop
                before=bytes(state);value=c.c_int32(99)
                assert not query(c.byref(state),index,c.byref(value))
                assert value.value==uc.reg_read(UC_X86_REG_EAX) and bytes(state)==before
                queries+=1
    for index in (-1,256,2147483647):
        value=c.c_int32(99);assert query(c.byref(state),index,c.byref(value))==-1 and value.value==99
    return dict(result='PASS',updates=updates,queries=queries,scope='Original complete successful keyboard loop4119af..411a42 and full query21 dispatcher, all256 keys, mode/held/active/suppression state over3 consecutive frames. No DirectInput polling or platform mapping proof.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
