"""Compare the native PlaneTriggerQuadrant result to the complete PC routine."""
import argparse
import ctypes
import hashlib
import math
from pathlib import Path
import random
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable, library):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(base, (len(image) + 4095) & ~4095)
    cpu.mem_write(base, image)
    arena = 0x10000000
    cpu.mem_map(arena, 32768)
    actor, output, stack, stop = arena + 1024, arena + 4096, arena + 8192, arena + 16384
    native = ctypes.CDLL(str(library.resolve())).messiah_trigger_quadrant
    ptr = ctypes.POINTER(ctypes.c_float)
    native.argtypes = [ptr, ptr, ctypes.c_int, ptr]
    rng = random.Random(78)
    pairs = [((0, 0), (0, 0))]
    for angle in range(0, 360, 45):
        for offset in (-0.001, 0, 0.001):
            rad = math.radians(angle + offset)
            pairs.append(((math.sin(rad), math.cos(rad)), (0, 1)))
    for _ in range(512):
        pairs.append(tuple(tuple(rng.uniform(-30, 30) for _ in range(2)) for _ in range(2)))
    for normal, facing in pairs:
        n = (ctypes.c_float * 3)(normal[0], 0, normal[1])
        orientation = (ctypes.c_float * 12)()
        orientation[2], orientation[8] = facing[0], -facing[1]
        cpu.mem_write(actor + 0x6c, bytes(n))
        cpu.mem_write(actor + 0x78, bytes(orientation))
        for mode in (0, 1, -1):
            cpu.mem_write(stack, struct.pack('<IIIi', stop, actor, output, mode))
            cpu.reg_write(UC_X86_REG_ESP, stack)
            cpu.emu_start(0x450050, stop, count=1000)
            assert cpu.reg_read(UC_X86_REG_EIP) == stop
            expected, = struct.unpack('<f', cpu.mem_read(output, 4))
            result = ctypes.c_float(-1)
            assert native(n, orientation, mode, ctypes.byref(result)) == 0
            assert result.value == expected, (normal, facing, mode, result.value, expected)
    print(f'PASS {len(pairs)*3} original plane trigger quadrant cases')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    check(args.executable, args.library)
