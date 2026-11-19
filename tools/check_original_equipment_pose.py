"""Compare the PC's positive bone attachment path with native pose composition."""
import argparse
import ctypes as ct
import hashlib
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP


def check(executable, library):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported reference executable')
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    parent, child, model, child_model, resource, bones, offset, local, stack = (
        base+i for i in (0,0x400,0x800,0xc00,0x1000,0x2000,0x4000,0x5000,0xa000))
    matrix = ct.c_float * 12
    compose = ct.CDLL(str(library.resolve())).messiah_pose_compose
    compose.argtypes = [matrix, matrix, matrix]
    def put(addr, fmt, *values):
        cpu.mem_write(addr, struct.pack('<'+fmt, *values))
    put(parent+0x10, 'I', model)
    put(model+0x5c, 'I', bones)
    put(child_model+0x14, 'I', resource)
    put(child+0x228, 'II', offset, local)
    rng = random.Random(0x464d2b)
    for i in range(256):
        bone = i % 24
        bone_matrix = matrix(*(rng.uniform(-2,2) for _ in range(9)), *(rng.uniform(-500,500) for _ in range(3)))
        pickup = matrix(*(rng.uniform(-1,1) for _ in range(9)), *(rng.uniform(-20,20) for _ in range(3)))
        put(child+0x224, 'h', bone)
        cpu.mem_write(bones+48*bone, bytes(bone_matrix))
        cpu.mem_write(local, bytes(pickup))
        put(offset, '3f', *pickup[9:])
        for reg, value in ((UC_X86_REG_EBP,child),(UC_X86_REG_EDI,parent),
                           (UC_X86_REG_ESI,child_model),(UC_X86_REG_ESP,stack)):
            cpu.reg_write(reg,value)
        cpu.emu_start(0x464d2b,0x465164,count=1000)
        assert cpu.reg_read(UC_X86_REG_EIP)==0x465164
        expected = matrix()
        assert compose(pickup,bone_matrix,expected)==0
        assert bytes(cpu.mem_read(resource+0x108,48))==bytes(bone_matrix)
        assert bytes(cpu.mem_read(child+0x78,48))==bytes(expected), i
        assert bytes(cpu.mem_read(child+0x18,12))==bytes(expected)[36:]
    print('PASS 256 original positive bone attachments, all 12 world matrix components and published positions')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable',type=Path)
    parser.add_argument('library',type=Path)
    args=parser.parse_args()
    check(args.executable,args.library)
