"""Run the original City1 steam-volume contact and damage routine on boundary cases."""
import argparse
import hashlib
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('unknown original executable')
    image = pefile.PE(data=raw).get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    source, target, header, room, point, stack, stop = (base + 4096*i for i in range(7))

    def put(address, fmt, *values):
        cpu.mem_write(address, struct.pack('<' + fmt, *values))

    put(0x5d25b4, 'I', target)
    put(target + 0x14, 'I', header)
    put(target + 0x234, 'I', room)
    put(header + 12, 'B', 128)
    put(header + 23, 'B', 254)
    put(target + 0x18d, 'B', 8)
    put(target + 0x19c, 'H', 5)
    put(target + 0x1a0, '3f', 1, 2, 3)
    put(room + 22, 'B', 1)
    for x, owner, health in ((39, 0, 100), (38, target, 100), (38, 0, 65)):
        put(target + 0x1dc, '2h', 100, 100)
        put(source + 0x268, 'I', owner)
        put(point, '3f', x, -2, -3)
        put(stack, 'IIIfIIII', stop, source, point, 35, 32, 128, 35, 4)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x44bbd0, stop, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        assert struct.unpack('<h', cpu.mem_read(target + 0x1dc, 2))[0] == health
        assert cpu.mem_read(target + 0x212, 1)[0] == (4 if health == 65 else 0)
    print('PASS original steam contact: strict radius, excluded owner and damage 35 with FX bit 4')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
