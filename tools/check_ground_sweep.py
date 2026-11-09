"""Compare ground-check geometry and call arguments against original x86 code."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct

class Ground(c.Structure):
    _fields_ = [('start', c.c_float * 3), ('end', c.c_float * 3), ('radius', c.c_float)]

def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor = 0x10000000
    stack = actor+8192
    u.mem_map(actor, 16384)
    native = c.CDLL(str(library.resolve()))
    fn = native.messiah_collision_ground_sweep
    fn.argtypes = [c.POINTER(c.c_float), c.POINTER(c.c_float), c.c_uint16, c.POINTER(Ground)]
    rng = random.Random(0x448a9f)
    for case in range(4096):
        base = (c.c_float*3)(*(rng.uniform(-1e6,1e6) for _ in range(3)))
        offset = (c.c_float*3)(*(rng.uniform(-100,100) for _ in range(3)))
        if case%4 == 0:
            base[1] = rng.choice([0.,-0.,20.,16777216.,-16777216.])
            offset[1] = rng.choice([0.,-0.,0.5,-0.5])
        radius = rng.randrange(65536)
        u.mem_write(actor+0x30, bytes(base))
        u.mem_write(actor+0x1ac, bytes(offset))
        u.mem_write(actor+0x19e, struct.pack('<H',radius))
        u.mem_write(actor+0x234, struct.pack('<I',0x12345678))
        u.reg_write(UC_X86_REG_EBP,actor)
        u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x448a9f,0x448b18,count=100)
        assert u.reg_read(UC_X86_REG_EIP)==0x448b18
        u.emu_start(0x448b63,0x448bca,count=100)
        assert u.reg_read(UC_X86_REG_EIP)==0x448bca
        out=Ground()
        assert fn(base,offset,radius,c.byref(out))==0
        expected=bytes(u.mem_read(stack+0x34,24))+bytes(u.mem_read(stack+0xc,4))
        assert bytes(out)==expected, case
        # Scene, start/end, query kind, iteration limit, mode and optional state.
        args=bytes(u.mem_read(stack,48))
        assert struct.unpack_from('<III',args)==(0x12345678,stack+0x34,stack+0x40)
        assert struct.unpack_from('<III',args,16)==(0,1,0)
        assert args[28]==1 and args[40]==1 and args[44]==1
        assert struct.unpack_from('<II',args,32)==(stack+0x30,0)
    return dict(result='PASS',cases=4096,scope='Ground-check input geometry and collision-call arguments only; no action gate, scene traversal or actor update.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path)
    p.add_argument('library',type=Path)
    a=p.parse_args()
    print(json.dumps(check(a.exe,a.library),indent=2))
