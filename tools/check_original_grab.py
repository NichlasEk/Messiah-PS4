"""Compare the grab pose classification to an actual in-range original actor."""
import argparse
import ctypes
import hashlib
import math
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable, library):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unexpected reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    observer = 0x10000000
    cpu.mem_map(observer, 65536)
    target, scene, model, node, output, stack, stop = (
        observer + offset for offset in (4096, 8192, 12288, 16384, 20480, 32768, 60000)
    )

    def word(address, value):
        cpu.mem_write(address, struct.pack("<I", value))

    word(0x5d25b4, target)
    word(target + 0x194, 0x100)
    word(target + 0x234, scene)
    cpu.mem_write(scene + 0x16, bytes([1]))
    word(target + 0x10, model)
    word(model + 0x5c, node)
    fn = ctypes.CDLL(str(library.resolve())).messiah_collision_grab_mask
    pair = ctypes.c_float * 2
    fn.argtypes = [pair, pair, pair, ctypes.c_float]
    counts = {}
    for elevation in (-1, 1):
        cpu.mem_write(node + 0x1c, struct.pack("<f", elevation))
        for position in [None, *range(0, 360, 5)]:
            angle = math.radians(position or 0)
            delta = pair(math.cos(angle), math.sin(angle)) if position is not None else pair(0, 0)
            cpu.mem_write(target + 0x18, struct.pack("<fff", delta[0], 0, delta[1]))
            for facing in range(0, 360, 5):
                angle = math.radians(facing)
                roots = ((1, 0), (0, 1), (-0.6, 0.8), (0, 0), (1.5, -0.5))
                root = pair(*roots[((position or 0) + facing) // 5 % len(roots)])
                cpu.mem_write(node + 0x0c, struct.pack("<fff", root[0], 0, root[1]))
                front = pair(math.cos(angle), math.sin(angle))
                cpu.mem_write(observer + 0x90, struct.pack("<fff", front[0], 0, front[1]))
                cpu.mem_write(stack, struct.pack("<IIfI", stop, observer, 5, output))
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x44c5a0, stop, count=1000)
                assert cpu.reg_read(UC_X86_REG_EIP) == stop
                expected, = struct.unpack("<f", cpu.mem_read(output, 4))
                actual = fn(delta, root, front, elevation)
                assert actual == expected, (position, facing, elevation, actual, expected)
                counts[actual] = counts.get(actual, 0) + 1
    print(f"PASS {sum(counts.values())} original grab poses, mask counts {sorted(counts.items())}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.library)
