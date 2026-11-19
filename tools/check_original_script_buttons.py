"""Compare current and previous script button queries against the local game."""
import argparse
import ctypes as c
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable, library):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    stack, stop = base + 32768, base + 60000
    lib = c.CDLL(str(library.resolve()))
    world = c.c_void_p()
    lib.messiah_world_actors_create.argtypes = [c.c_size_t, c.c_size_t, c.POINTER(c.c_void_p)]
    lib.messiah_world_input_step.argtypes = [c.c_void_p, c.c_uint32]
    lib.messiah_world_input_step.restype = None
    lib.messiah_world_input_query.argtypes = [c.c_void_p, c.c_int16, c.c_int32, c.POINTER(c.c_int32)]
    lib.messiah_world_actors_destroy.argtypes = [c.c_void_p]
    lib.messiah_world_actors_destroy.restype = None
    assert lib.messiah_world_actors_create(1, 1024 * 1024, c.byref(world)) == 0
    lib.messiah_world_input_axes.argtypes = [c.c_void_p, c.c_float, c.c_float, c.c_float]
    lib.messiah_world_input_axes.restype = None
    lib.messiah_world_axis_query.argtypes = [c.c_void_p, c.c_int16, c.POINTER(c.c_float)]
    previous = cases = axes = 0
    try:
        for buttons in (0, 0x40000, 0x40000, 0x40004, 4, 0, 0xffffffff, 0x80000000, 0):
            lib.messiah_world_input_step(world, buttons)
            cpu.mem_write(0x5ce318, struct.pack("<II", previous, buttons))
            for query in (53, 78):
                for mask in (0, 4, 0x40000, 0x40004, 0x80000000, 0xffffffff):
                    cpu.mem_write(stack, struct.pack("<6I", stop, base, 0, query, mask, base + 512))
                    cpu.reg_write(UC_X86_REG_ESP, stack)
                    cpu.emu_start(0x44e1f0, stop, count=200)
                    assert cpu.reg_read(UC_X86_REG_EIP) == stop
                    result = c.c_int32()
                    assert lib.messiah_world_input_query(world, query, mask, c.byref(result)) == 0
                    assert result.value == c.c_int32(cpu.reg_read(UC_X86_REG_EAX)).value
                    cases += 1
            previous = buttons
        for sample in (-1, -.71, -.7, -.6, -.3, -.2, -0.0, .2, .3, .6, .7, .71, 1):
            turn, forward, side = sample, -sample, sample / 2
            lib.messiah_world_input_axes(world, turn, forward, side)
            cpu.mem_write(0x7fe754, struct.pack("<3f", side, forward, turn))
            for query in (54, 55, 56):
                output = base + 512
                cpu.mem_write(stack, struct.pack("<6I", stop, base, 0, query, 0xffffffff, output))
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x44e1f0, stop, count=200)
                assert cpu.reg_read(UC_X86_REG_EIP) == stop
                assert cpu.reg_read(UC_X86_REG_EAX) == 100000000
                actual = c.c_float()
                assert lib.messiah_world_axis_query(world, query, c.byref(actual)) == 0
                assert bytes(actual) == bytes(cpu.mem_read(output, 4))
                axes += 1
    finally:
        lib.messiah_world_actors_destroy(world)
    print(f"PASS {axes} original versus native analog float payloads")
    print(f"PASS {cases} original versus native current/previous masked button queries")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.library)
