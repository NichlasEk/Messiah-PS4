"""Compare motion broad-phase sphere construction against original x87 code."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    uc.mem_map(0x10000000, 65536)
    uc.reg_write(UC_X86_REG_FPCW, 0x37f)
    lib = c.CDLL(str(library.resolve()))
    vector = c.c_float*3
    fn = lib.messiah_collision_motion_sphere
    fn.argtypes = [c.POINTER(c.c_float), c.POINTER(c.c_float), c.c_float,
                   c.c_float, c.POINTER(c.c_float), c.POINTER(c.c_float)]
    rng = random.Random(0x42a48e)
    cases = [((0,0,0),(0,0,1),0,0), ((1,2,3),(0,0,1),6,2),
             ((-0.,0.,-0.),(-0.,0.,-0.),0,0)]
    for _ in range(5000):
        cases.append((tuple(rng.uniform(-1e6,1e6) for _ in range(3)),
                      tuple(rng.uniform(-1,1) for _ in range(3)),
                      10**rng.uniform(-12,6), 10**rng.uniform(-12,4)))
    for start, direction, scale, body_radius in cases:
        start, direction = vector(*start), vector(*direction)
        uc.mem_write(0x5b1944, bytes(start))
        uc.mem_write(0x5b195c, bytes(direction))
        uc.mem_write(0x5b1968, struct.pack('<f',scale))
        uc.mem_write(0x5b1978, struct.pack('<f',body_radius))
        uc.reg_write(UC_X86_REG_ESP, 0x10008000)
        # Execute the actual construction block, stopping before scene dispatch.
        uc.emu_start(0x42a48e, 0x42a4f6, timeout=1_000_000, count=100)
        if uc.reg_read(UC_X86_REG_EIP) != 0x42a4f6:
            raise ValueError(f'Original exceeded execution bound at {uc.reg_read(UC_X86_REG_EIP):08x}')
        center, radius = vector(), c.c_float()
        if fn(start,direction,scale,body_radius,center,c.byref(radius)):
            raise ValueError('Native rejected finite case')
        if bytes(center)+bytes(radius) != bytes(uc.mem_read(0x5b197c,16)):
            raise ValueError('Sphere mismatch')
    return dict(result='PASS', original_comparisons=len(cases),
                scope='Original 0x42a48e..0x42a4f6 construction block only; caller direction/scale retained, not actor response or world collision.')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path)
    p.add_argument('library',type=Path)
    a = p.parse_args()
    print(json.dumps(compare(a.executable,a.library),indent=2))
