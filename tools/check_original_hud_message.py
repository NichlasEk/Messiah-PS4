"""Exercise the original Message opcode, its language lookup and active slot."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    frame, operation, language = base+49152, base+1024, base+4096
    cpu.mem_write(frame+8, struct.pack("<I", base))
    cpu.mem_write(frame-0x3a8, struct.pack("<I", operation))
    cpu.mem_write(0x5ce2d0, struct.pack("<I", language))
    for index, text in enumerate((b"FIRST", b"SECOND")):
        cpu.mem_write(language+256*index, text+bytes(1))
    for index, duration, scale, expected in ((0,120,10,(10,120)), (0,99,20,(10,120)), (1,60,5,(5,60))):
        cpu.mem_write(operation, struct.pack("<4I",36,duration,scale,index)+bytes(16))
        cpu.reg_write(UC_X86_REG_EBP,frame)
        cpu.reg_write(UC_X86_REG_ESP,frame-8192)
        cpu.emu_start(0x45bfe0,0x45ea56,count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert struct.unpack("<2f",cpu.mem_read(0x7179e8,8))==expected
        assert cpu.mem_read(0x7179f0,7).split(bytes(1))[0]==(b"FIRST",b"SECOND")[index]
    print("PASS original Message opcode: language selection, duration, scale, duplicate and replacement")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    verify(parser.parse_args().executable)
