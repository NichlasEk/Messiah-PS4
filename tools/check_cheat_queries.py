"""Compare original consuming cheat-code queries and shared state changes."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
class Game(c.Structure):
    _fields_=[('counter',c.c_uint32),('valid',c.c_uint32),('ai_vision',c.c_uint8),('cheat_codes',c.c_uint32*3)]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;stack=actor+32768;output=actor+4096;stop=actor+61440;uc.mem_map(actor,65536)
    lib=c.CDLL(str(library.resolve()));query=lib.messiah_game_query
    query.argtypes=[c.POINTER(Game),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    take=lib.messiah_game_cheat_query
    take.argtypes=query.argtypes
    publish=lib.messiah_game_cheats_set
    publish.argtypes=[c.POINTER(Game),c.POINTER(c.c_uint32)]
    rng=random.Random(5);count=0
    for case in range(4096):
        values=[rng.getrandbits(32) for _ in range(3)]
        state=Game(71,3,1);codes=(c.c_uint32*3)(*values)
        assert not publish(c.byref(state),codes)
        for address,value in zip((0x5d44cc,0x5d44c8,0x5d44c4),values):
            uc.mem_write(address,struct.pack('<I',value))
        for query_id in (5,10,11,5,10,11):
            mask=(0,-1,-2147483648,1,rng.randrange(-2147483648,2147483648))[case%5]
            uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,query_id,mask,output))
            uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x44e1f0,stop,count=1000)
            assert uc.reg_read(UC_X86_REG_EIP)==stop
            actual=c.c_int32(77)
            assert not take(c.byref(state),query_id,mask,c.byref(actual))
            assert actual.value==c.c_int32(uc.reg_read(UC_X86_REG_EAX)).value
            expected=[struct.unpack('<I',uc.mem_read(a,4))[0] for a in (0x5d44cc,0x5d44c8,0x5d44c4)]
            assert list(state.cheat_codes)==expected
            assert state.counter==71 and state.valid==7 and state.ai_vision==1
            count+=1
    before=bytes(state);out=c.c_int32(77)
    assert take(c.byref(state),999,-1,c.byref(out))==-1 and bytes(state)==before and out.value==77
    state.valid=3;before=bytes(state)
    assert take(c.byref(state),5,-1,c.byref(out))==-1 and bytes(state)==before and out.value==77
    return dict(result='PASS',comparisons=count,scope='Full original44e1f0 queries5/10/11; return and all three consumed cheat-code words, repeated reads and independent game fields. No keyboard sequence parser or controller integration proof.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
