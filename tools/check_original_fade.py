"""Measure FadeToBlack's RGB curve using the local PC executable."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_EBP, UC_X86_REG_ESP


def measure(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    cpu.mem_map(0x10000000, 65536)
    cpu.reg_write(UC_X86_REG_ESP, 0x10008000)
    cpu.reg_write(UC_X86_REG_EBP, 0x10009000)
    digest = 2166136261
    for mode, frames in [(0, 500), (1, 49), (0, 3), (1, 1), (2, 2)]:
        cpu.reg_write(UC_X86_REG_EAX, mode)
        cpu.emu_start(0x4560f2, 0x45ea56, count=30)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x45ea56
        for _ in range(frames):
            cpu.emu_start(0x489054, 0x489106, count=80)
            assert cpu.reg_read(UC_X86_REG_EIP) == 0x489106
            rgb = cpu.mem_read(0x4f74f8, 12)
            for byte in rgb:
                digest = ((digest ^ byte)*16777619) & 0xffffffff
        print(f"mode={mode} frames={frames} red={struct.unpack_from('<f',rgb)[0]:.9g} fnv={digest:08x}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    measure(parser.parse_args().executable)
