"""Compare original global game-counter reads, increment and reset values."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
class Game(c.Structure):
    _fields_=[('counter',c.c_uint32),('valid',c.c_uint32),('ai_vision',c.c_uint8),('cheat_codes',c.c_uint32*3),('cheat_keys',c.c_uint32),('script_flags',c.c_uint32),('last_script_flag',c.c_int32),('level_index',c.c_uint32),('camera_override',c.c_uint8),('script_random',c.c_uint32*3)]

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
    advance=lib.messiah_game_counter_advance;advance.argtypes=[c.POINTER(Game)]
    set_counter=lib.messiah_game_counter_set;set_counter.argtypes=[c.POINTER(Game),c.c_uint32]
    resets=[]
    for start,end in ((0x42e0ba,0x42e0db),(0x444009,0x444013),(0x47239a,0x4723c1)):
        uc.mem_write(0x715390,b'\xa5'*4);uc.emu_start(start,end,count=50)
        if uc.reg_read(UC_X86_REG_EIP)!=end:raise ValueError('Reset block bound')
        value=struct.unpack('<I',uc.mem_read(0x715390,4))[0];state=Game(99,8)
        if set_counter(c.byref(state),value) or state.counter!=value or state.valid!=9:raise ValueError('Snapshot publication failed')
        resets.append(value)
    rng=random.Random(28);count=0
    for case in range(4096):
        counter=(0,1,2,3,0x7fffffff,0x80000000,0xffffffff,rng.getrandbits(32))[case%8]
        state=Game(counter,9);uc.mem_write(0x715390,struct.pack('<I',counter))
        mask=rng.randrange(-2147483648,2147483648)
        uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,28,mask,output));uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x44e1f0,stop,timeout=100000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Query bound')
        expected=c.c_int32(uc.reg_read(UC_X86_REG_EAX)).value;actual=c.c_int32()
        if query(c.byref(state),28,mask,c.byref(actual)) or actual.value!=expected:raise ValueError('Query mismatch')
        uc.emu_start(0x463724,0x46372a,count=2)
        if uc.reg_read(UC_X86_REG_EIP)!=0x46372a:raise ValueError('Increment bound')
        if advance(c.byref(state)) or state.counter!=struct.unpack('<I',uc.mem_read(0x715390,4))[0] or state.valid!=9:raise ValueError('Increment mismatch')
        count+=1
    return dict(result='PASS',query_comparisons=count,increment_comparisons=count,reset_values=resets,
        scope='Original44e1f0 query28, isolated463724 increment and three reset blocks. Snapshot/integer semantics only; not full level initialization or scheduler execution.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
