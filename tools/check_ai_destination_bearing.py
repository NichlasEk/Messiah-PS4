"""Compare the distant-destination steering correction with the original PC code."""
import argparse
import ctypes as c
import hashlib
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP


def check(exe, library):
    data = exe.read_bytes()
    assert hashlib.sha256(data).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor, stack = 0x10000000, 0x10004000
    cpu.mem_map(actor, 65536)
    fn = None
    if library:
        fn = c.CDLL(str(library.resolve())).messiah_ai_distant_bearing
        fn.argtypes, fn.restype = [c.c_float], c.c_float
    last = None
    for i in range(-8192, 8193):
        angle = i/4
        cpu.reg_write(UC_X86_REG_ESI, actor)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.mem_write(actor+0x68, struct.pack('<f', angle))
        cpu.emu_start(0x4ba586, 0x4ba5e3, count=100)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x4ba5e3
        expected, = struct.unpack('<f', cpu.mem_read(actor+0x68, 4))
        if fn:
            assert fn(angle) == expected, (angle, fn(angle), expected)
        elif expected-angle != last:
            print(angle, expected-angle)
        last = expected-angle
    if fn:
        print('PASS 16385 bearings including all original steering thresholds')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('library', nargs='?', type=Path)
    args = parser.parse_args()
    check(args.exe, args.library)
