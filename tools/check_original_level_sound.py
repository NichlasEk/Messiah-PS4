"""Compare the original level transition and destructive scene-sound query with C."""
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
    stop, stack = base + 60000, base + 32768
    lib = c.CDLL(str(library.resolve()))
    world = c.c_void_p()
    lib.messiah_world_actors_create.argtypes = [c.c_size_t, c.c_size_t, c.POINTER(c.c_void_p)]
    lib.messiah_world_actors_destroy.argtypes = [c.c_void_p]
    lib.messiah_world_actors_destroy.restype = None
    lib.messiah_world_begin_level_loop.argtypes = [c.c_void_p]
    lib.messiah_world_take_scene_sound_init.argtypes = [c.c_void_p, c.POINTER(c.c_int32)]
    lib.messiah_world_game.argtypes = [c.c_void_p]
    lib.messiah_world_game.restype = c.c_void_p
    lib.messiah_game_query.argtypes = [c.c_void_p, c.c_int16, c.c_int32, c.POINTER(c.c_int32)]
    assert not lib.messiah_world_actors_create(1, 1024 * 1024, c.byref(world))
    try:
        result = c.c_int32()
        for _ in range(2):
            cpu.emu_start(0x443fe8, 0x444013, count=32)
            assert not lib.messiah_world_begin_level_loop(world)
            for query in (28, 98, 98, 28):
                cpu.mem_write(stack, struct.pack("<6I", stop, base, 0, query, 0xffffffff, base + 512))
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x44e1f0, stop, count=200)
                assert cpu.reg_read(UC_X86_REG_EIP) == stop
                if query == 98:
                    assert not lib.messiah_world_take_scene_sound_init(world, c.byref(result))
                    assert bytes(cpu.mem_read(0x5d2588, 8)) == bytes(8)
                else:
                    assert not lib.messiah_game_query(lib.messiah_world_game(world), query, -1, c.byref(result))
                assert result.value == cpu.reg_read(UC_X86_REG_EAX)
    finally:
        lib.messiah_world_actors_destroy(world)
    print("PASS two level transitions with counter reads, first sound initialization and repeated reads")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("library", type=Path)
    args = parser.parse_args()
    verify(args.executable, args.library)
