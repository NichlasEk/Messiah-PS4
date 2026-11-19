"""Compare native object poses with the PC keyframe and parent-matrix instructions."""
import argparse
import ctypes as c
import hashlib
import math
from pathlib import Path
import random
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP


def check(exe, library):
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1"
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 0x10000)
    left, right, obj, parent, dest, stack = [base+i for i in (0,44,256,512,1024,8192)]
    fn = c.CDLL(str(library.resolve())).messiah_object_pose
    matrix = c.c_float * 12
    fn.argtypes = [c.c_void_p, c.c_void_p, c.c_float, c.POINTER(c.c_float), c.POINTER(c.c_float)]
    rng = random.Random(0x481b90)
    worst = 0
    for n in range(2048):
        keys = []
        for k in range(2):
            quat = [rng.uniform(-1,1) for _ in range(4)]
            norm = math.sqrt(sum(v*v for v in quat))
            q = [v/norm for v in quat]
            if n%8 == 0:
                q = [0,0,0,(-1)**k]
            key = struct.pack('<3f12x4f4x', *(rng.uniform(-9000,9000) for _ in range(3)), *q)
            keys.append(key)
        transform = matrix(*(rng.uniform(-2,2) for _ in range(12))) if n%2 else None
        f = (0,1,0.5,rng.randrange(65536)/65536)[n%4]
        cpu.mem_write(left,b''.join(keys))
        cpu.mem_write(stack+0x1d8,struct.pack('<d',f))
        for offset,word in ((0x1fc,0),(0x200,left),(0x1f8,right)):
            cpu.mem_write(stack+offset,struct.pack('<I',word))
        cpu.mem_write(obj+24,struct.pack('<I',parent if transform is not None else 0))
        if transform is not None:
            cpu.mem_write(parent+48,bytes(transform))
        for reg,val in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EDI,dest),(UC_X86_REG_ESI,obj),(UC_X86_REG_EBP,obj)):
            cpu.reg_write(reg,val)
        cpu.emu_start(0x481b90,0x481ca0,count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP)==0x481ca0
        expected = struct.unpack('<12f',cpu.mem_read(dest,48))
        actual = matrix()
        assert fn(*keys,f,transform,actual)==0
        error=max(abs(a-b) for a,b in zip(actual,expected))
        assert error<=1e-5,(n,list(actual),expected,error)
        worst=max(error,worst)
    print(f"PASS 2048 PC object poses with translation, rotation and optional parent; max absolute error {worst}")


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    parser.add_argument('library',type=Path)
    args=parser.parse_args()
    check(args.exe,args.library)
