"""Exercise the PC global-program prologue with distinct player and script actors."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def check(path):
    raw = path.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 0x10000)
    script_actor, player, stack = base, base + 0x1000, base + 0x8000
    registry = 0x5d25c0

    def write(address, value):
        cpu.mem_write(address, struct.pack('<I', value))

    def read(address):
        return struct.unpack('<I', cpu.mem_read(address, 4))[0]

    for has_player in (False, True):
        write(registry + 8, base + 0x2000)
        write(registry + 12, base + 0x3000)
        write(registry + 20, script_actor)
        write(script_actor + 0x218, 0)
        write(script_actor + 0x234, 17)
        write(player + 0x218, base + 0x4000)
        write(player + 0x234, 42)
        write(0x715398, player if has_player else 0)
        write(stack + 0x90, registry)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x463382, 0x46340a, count=256)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x46340a
        assert read(stack) == script_actor
        assert read(stack + 4) == read(registry + 12)
        assert read(script_actor + 0x218) == read(0x5d25c8)
        assert read(player + 0x218) == base + 0x4000
        assert read(script_actor + 0x234) == (42 if has_player else 17)
    print('PASS PC 463382..46340a: script actor uses global variables; player supplies scene when present')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    check(parser.parse_args().exe)
