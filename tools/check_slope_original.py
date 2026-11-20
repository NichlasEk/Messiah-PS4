"""Compare Slope with the PC dispatcher on explicit contact normals."""
import argparse
import ctypes
import hashlib
import json
import math
from pathlib import Path
import random
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def compare(executable, library):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    pc = Uc(UC_ARCH_X86, UC_MODE_32)
    pc.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    pc.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor = 0x10000000
    frame = actor + 49152
    op = actor + 8192
    pc.mem_map(actor, 65536)
    pc.mem_write(frame + 8, struct.pack('<I', actor))
    pc.mem_write(frame - 0x3a8, struct.pack('<I', op))
    native = ctypes.CDLL(str(library.resolve())).messiah_collision_slope
    native.argtypes = [ctypes.c_float, ctypes.c_int32, ctypes.c_uint16]
    rng = random.Random(54)
    normals = [-1., -0., 0., 1., -1.01, 1.01, math.nan, math.inf]
    normals.extend(math.cos(math.radians(x)) for x in (9, 10, 45, 80, 81, 89.94, 89.95, 89.96))
    normals.extend(rng.uniform(-1, 1) for _ in range(64))
    count = 0
    for normal in normals:
        for degrees in (0, 10, 81, 89, 90, 180):
            for comparison in range(8):
                flags = rng.getrandbits(32)
                pc.mem_write(actor + 8, struct.pack('<I', flags))
                pc.mem_write(0x5b1998, struct.pack('<f', normal))
                pc.mem_write(op, struct.pack('<BBHiH22x', 54, 0, 0, degrees, comparison))
                pc.reg_write(UC_X86_REG_EBP, frame)
                pc.reg_write(UC_X86_REG_ESP, frame - 8192)
                pc.emu_start(0x45d050, 0x45ea56, count=1000)
                assert pc.reg_read(UC_X86_REG_EIP) == 0x45ea56
                expected, = struct.unpack('<I', pc.mem_read(actor + 8, 4))
                actual = (flags & ~0x04000000) | (native(normal, degrees, comparison) << 26)
                if actual != expected:
                    raise ValueError((normal, degrees, comparison, hex(actual), hex(expected)))
                count += 1
    return {'result': 'PASS', 'comparisons': count}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.executable, args.library), indent=2))
