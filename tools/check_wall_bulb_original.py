"""Check the PC WallBulb registration and decay routines with a fixed allocator."""
import argparse
import hashlib
import math
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EBP


def check(exe):
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported original executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    arena = 0x10000000
    cpu.mem_map(arena, 65536)
    actor, bulb, stack, stop = (arena + n for n in (4096, 8192, 32768, 49152))
    # Stand in for the two allocator imports. The game owns every state update.
    cpu.mem_write(arena, b"\xb8" + struct.pack("<I", bulb) + b"\xc3")
    cpu.mem_write(arena + 16, b"\xc3")
    cpu.mem_write(0x4fda64, struct.pack("<I", arena))
    cpu.mem_write(0x4fda6c, struct.pack("<I", arena + 16))

    def run(start, end):
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(start, end, count=256)
        assert cpu.reg_read(UC_X86_REG_EIP) == end

    def register(position, radius):
        cpu.mem_write(actor + 0x18, struct.pack("<3f", *position))
        cpu.mem_write(stack, struct.pack("<IIf", stop, actor, radius))
        run(0x44d4b0, stop)

    updates = 0
    for initial in (0, 1, 15, 16, 127, 1000):
        cpu.mem_write(0x5ce32c, bytes(4))
        register((10, 20, 30), initial)
        assert bytes(cpu.mem_read(bulb, 16)) == struct.pack("<4f", 10, 20, 30, initial)
        register((-10, -20, -30), 500)
        assert bytes(cpu.mem_read(bulb, 16)) == struct.pack("<4f", -10, -20, -30, initial)
        remaining = initial
        while True:
            run(0x47b055, 0x47b099)
            remaining -= 15
            updates += 1
            assert struct.unpack("<f", cpu.mem_read(bulb + 12, 4))[0] == remaining
            pointer, = struct.unpack("<I", cpu.mem_read(0x5ce32c, 4))
            assert pointer == (bulb if remaining > 0 else 0)
            if not pointer:
                break
    print(f"PASS original WallBulb: 6 registrations and relocations, {updates} decay updates")

    # Exercise the original transform with an identity matrix and a bulb at the origin.
    source, result = arena + 16384, arena + 20480
    cpu.reg_write(UC_X86_REG_EBX, arena)
    cpu.reg_write(UC_X86_REG_ESI, source)
    cpu.reg_write(UC_X86_REG_EBP, result)
    cpu.mem_write(arena + 16, struct.pack("<II", arena + 24576, arena + 28672))
    cpu.mem_write(stack + 16, struct.pack("<12f", 1,0,0, 0,1,0, 0,0,1, 0,0,0))
    cpu.mem_write(stack + 0x48, struct.pack("<d", 1500))
    cpu.mem_write(stack + 0x58, struct.pack("<d", 10000))
    for x in (0, 1, 10, 50, -50, 99, 100, 101, 150):
        cpu.mem_write(source, struct.pack("<3f", x, 0, 0))
        run(0x483770, 0x48385b)
        px, py, pz, *gain = struct.unpack("<6f", cpu.mem_read(result, 24))
        if x:
            expected = x + 1500 / x if abs(x) < 100 else x
            assert math.isclose(px, expected, rel_tol=1e-6) and py == pz == 0
        else:
            assert all(math.isnan(v) for v in (px, py, pz))
        expected_gain = 0.1 if abs(x) < 100 else 1
        assert all(math.isclose(channel, expected_gain, rel_tol=1e-6) for channel in gain)
    print("PASS original WallBulb: 9 vertex transforms including boundary and centre")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe", type=Path)
    check(parser.parse_args().exe)
