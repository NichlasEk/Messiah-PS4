"""Verify type20 operands and the arguments supplied to the PC bone rotation list."""
import argparse
import hashlib
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW


def check(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    base = pe.OPTIONAL_HEADER.ImageBase
    emu = Uc(UC_ARCH_X86, UC_MODE_32)
    emu.mem_map(base, (len(image) + 4095) & ~4095)
    emu.mem_write(base, image)
    actor, op, frame = 0x10000000, 0x10001000, 0x10008000
    emu.mem_map(actor, 65536)
    emu.mem_write(frame + 8, struct.pack('<I', actor))
    emu.mem_write(frame - 0x3a8, struct.pack('<I', op))
    rng = random.Random(20)
    for case in range(128):
        node = rng.randrange(32)
        x, y, z = [rng.randint(-2048, 2048) for _ in range(3)] if case else (0, 0, 0)
        emu.mem_write(op, struct.pack('<BBHihh20x', 20, 0, node, x, y, z))
        emu.reg_write(UC_X86_REG_EBP, frame)
        emu.reg_write(UC_X86_REG_ESP, frame - 0x2000)
        emu.reg_write(UC_X86_REG_FPCW, 0x37f)
        emu.emu_start(0x45b250, 0x44dcb0, count=10000)
        assert emu.reg_read(UC_X86_REG_EIP) == 0x44dcb0
        sp = emu.reg_read(UC_X86_REG_ESP)
        args = struct.unpack('<IH2x7fI', emu.mem_read(sp + 4, 40))
        assert args == (actor, node, x, y, z, struct.unpack('<f', bytes.fromhex('3333333f'))[0], 1, 1, 1, 2)
    print('PASS 128 original RotateBone immediate calls, including Bob landing and signed XYZ angles.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
