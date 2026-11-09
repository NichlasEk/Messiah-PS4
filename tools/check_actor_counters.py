"""Compare all three original actor counter increment blocks with native state."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_actor_queries import Instance

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;uc.mem_map(actor,4096)
    uc.mem_write(actor,b'\xa5'*0x274);uc.reg_write(UC_X86_REG_EAX,actor)
    uc.emu_start(0x4452bf,0x4452cc,count=1000)
    if uc.reg_read(UC_X86_REG_EIP)!=0x4452cc or bytes(uc.mem_read(actor,0x274))!=bytes(0x274):raise ValueError('New actor zeroing mismatch')
    fn=c.CDLL(str(library.resolve())).messiah_actor_advance_counters;fn.argtypes=[c.POINTER(Instance)]
    rng=random.Random(190);comparisons=0
    for case in range(2048):
        active=(0,1,0x7fffffff,0x80000000,0xffffffff,rng.getrandbits(32))[case%6]
        short=(0,1,32767,32768,65535,rng.getrandbits(16))[case%6]
        for start,stop in ((0x44af55,0x44af7d),(0x44b08c,0x44b0b4),(0x462f70,0x462f85)):
            uc.mem_write(actor+0x190,struct.pack('<I',active));uc.mem_write(actor+0x214,struct.pack('<H',short))
            uc.reg_write(UC_X86_REG_EBP,actor);uc.reg_write(UC_X86_REG_EBX,actor)
            uc.emu_start(start,stop,count=100)
            if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Counter bound')
            state=Instance();state.active_time=active;state.field214=short;state.actor_flags=rng.getrandbits(32);state.state=rng.getrandbits(32)
            before=bytes(state)
            if fn(c.byref(state)):raise ValueError('Native increment failed')
            if state.active_time!=struct.unpack('<I',uc.mem_read(actor+0x190,4))[0] or state.field214!=struct.unpack('<H',uc.mem_read(actor+0x214,2))[0]:raise ValueError('Counter mismatch')
            state.active_time=active;state.field214=short
            if bytes(state)!=before:raise ValueError('Unrelated native field changed')
            comparisons+=1
    return dict(result='PASS',comparisons=comparisons,blocks=3,new_allocation_zeroing=True,
        scope='Original4452bf allocation zeroing and isolated44af55/44b08c/462f70 counter stages. Does not verify scheduler eligibility, intervening services or whole frame execution.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
