"""Compare contextual player action selection against the local game."""
import argparse
import ctypes as c
from itertools import product
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable, library):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    lib = c.CDLL(str(library.resolve()))
    action = lib.messiah_player_context_action
    action.argtypes = [c.c_uint32, c.c_uint32, c.c_uint8, c.c_int]
    action.restype = c.c_int32
    cpu.mem_write(0x715398, struct.pack("<I", base))
    cases = 0
    for flags, directions, kind, item in product(
        (0, 2, 4, 6, 0x2000, 0x2002, 0x2004, 0x2006),
        (0, 0x20000, 0x800000, 0x820000), (8, 0x48, 16), (0, 1)
    ):
        cpu.mem_write(base + 0x188, struct.pack("<I", flags))
        cpu.mem_write(base + 8, struct.pack("<I", directions))
        cpu.mem_write(base + 0x18d, bytes([kind]))
        cpu.mem_write(0x5d2578, struct.pack("<I", item))
        cpu.mem_write(0x5ce2dc, bytes(4))
        cpu.reg_write(UC_X86_REG_ESP, base + 32768)
        cpu.emu_start(0x4639ff, 0x463ab3, count=150)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x463ab3
        expected, = struct.unpack("<i", cpu.mem_read(0x5ce2dc, 4))
        assert action(flags, directions, kind, item) == expected, (flags, directions, kind, item)
        cases += 1
    print(f"PASS {cases} original versus native context actions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.library)
