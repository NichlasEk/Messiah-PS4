"""Measure GlobalAmbient in MessiahD3D's CMP dispatcher using immediate operands."""
import argparse
import ctypes as c
from hashlib import sha256
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def compare_world(library, samples, scale):
    lib = c.CDLL(str(library.resolve()))
    world = c.c_void_p()
    lib.messiah_world_actors_create.argtypes = [c.c_size_t, c.c_size_t, c.POINTER(c.c_void_p)]
    lib.messiah_world_ambient.argtypes = [c.c_void_p]
    lib.messiah_world_ambient.restype = c.POINTER(c.c_float)
    lib.messiah_world_set_ambient.argtypes = [c.c_void_p, c.POINTER(c.c_double)]
    lib.messiah_world_actors_destroy.argtypes = [c.c_void_p]
    lib.messiah_world_actors_destroy.restype = None
    assert lib.messiah_world_actors_create(1, 1048576, c.byref(world)) == 0
    try:
        storage = lib.messiah_world_ambient(world)
        assert c.string_at(storage, 12) == struct.pack("<3f", 1, 1, 1)
        fractions = (0.125, 17.75, -48.5)
        for rgb, expected in [*samples, (fractions, struct.pack("<3f", *(x*scale for x in fractions)))]:
            assert lib.messiah_world_set_ambient(world, (c.c_double*3)(*rgb)) == 0
            assert c.string_at(storage, 12) == expected
        assert lib.messiah_world_set_ambient(world, (c.c_double*3)(42, float("nan"), 2)) != 0
        assert c.string_at(storage, 12) == expected
    finally:
        lib.messiah_world_actors_destroy(world)
    print("PASS native world default, three original writes, fractional channels and atomic rejection")


def verify(path, library=None):
    raw = path.read_bytes()
    if sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    op, actor, frame = base, base + 512, base + 32768
    cpu.mem_write(frame + 8, struct.pack("<I", actor))
    cpu.mem_write(frame - 0x3a8, struct.pack("<I", op))
    scale, = struct.unpack("<f", pe.get_data(0x40b1cc, 4))
    prior = struct.pack("<3f", .25, .5, .75)
    samples = []
    for gate in (None, 0x7152fc, 0x716068, 0x716064):
        for channels in ((0, 150, 255), (255, 255, 255), (-1, 256, 511)):
            record = bytearray(32)
            record[0] = 4
            struct.pack_into("<hIhh", record, 2, channels[2], 119, *channels[:2])
            cpu.mem_write(op, bytes(record))
            cpu.mem_write(0x4f74f8, prior)
            if gate is not None:
                cpu.mem_write(gate, bytes([1]))
            cpu.reg_write(UC_X86_REG_EBP, frame)
            cpu.reg_write(UC_X86_REG_ESP, frame - 8192)
            cpu.emu_start(0x455e10, 0x45ea56, count=3000)
            assert cpu.reg_read(UC_X86_REG_EIP) == 0x45ea56
            expected = prior if gate else struct.pack("<3f", *(v*scale for v in channels))
            assert bytes(cpu.mem_read(0x4f74f8, 12)) == expected
            if gate is None:
                samples.append((channels, bytes(cpu.mem_read(0x4f74f8, 12))))
            else:
                cpu.mem_write(gate, bytes([0]))
    if library:
        compare_world(library, samples, scale)
    print("PASS 12 original GlobalAmbient cases including signed RGB, white and three inhibit gates")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("--library", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.library)
