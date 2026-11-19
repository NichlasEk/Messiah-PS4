"""Exercise the PC handlers used by the City1 cargo laser and duct music."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP


def check(executable):
    raw = executable.read_bytes()
    if sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(base, (len(image) + 4095) & ~4095)
    cpu.mem_write(base, image)
    arena = 0x10000000
    stack, actor, stop = arena + 8192, arena + 16384, arena + 24576
    cpu.mem_map(arena, 32768)

    def run(start, end, args):
        cpu.mem_write(stack, args)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(start, end, count=512)
        assert cpu.reg_read(UC_X86_REG_EIP) == end

    contacts = 0
    for previous in (0, 1, 16, 64, 128, 255):
        for mask in (0, 8, 16, 0xd1, 0xffff):
            for mode in (8, 36, 38, 0):
                cpu.mem_write(actor + 0x1c1, bytes([previous]))
                run(0x450a10, 0x44b970, struct.pack('<4I', stop, actor, mode, mask))
                args = cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP) + 4, 16)
                target, flags, damage, hit = struct.unpack('<4I', args)
                expected = (mask if mode in (8, 36) else 0) & ~(previous & 0xd1)
                assert (target, flags & 0xffff, damage, hit) == (actor, expected, 0, 0x200000)
                contacts += 1

    fades = 0
    for level in (0, 20, 35, 60):
        for target in (-10, 0, 20, 60, 100):
            for ticks in (1, 4, 60):
                cpu.mem_write(0x4f1744, struct.pack('<f', level))
                run(0x43e2d0, stop, struct.pack('<Ifi', stop, target, ticks))
                step, previous, remaining = struct.unpack('<3f', cpu.mem_read(0x5cdfc0, 12))
                expected = (level - min(60, max(0, target))) / ticks
                assert abs(step - expected) < 1e-6 and previous == -1 and remaining == ticks
                fades += 1
    print(f'PASS original PC handlers: {contacts} filtered contacts, {fades} music fade schedules')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    check(parser.parse_args().exe)
