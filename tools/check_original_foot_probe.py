"""Measure the original humanoid CheckFootCollision inputs to its scene sweep."""
import argparse
import hashlib
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    base = 0x10000000
    actor, model, descriptor, pose, frame = (base + n * 4096 for n in (0, 1, 2, 3, 9))

    def run(left, right, tall, actor_type, distance):
        cpu = Uc(UC_ARCH_X86, UC_MODE_32)
        cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
        cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
        cpu.mem_map(base, 65536)

        def write(address, fmt, *values):
            cpu.mem_write(address, struct.pack("<" + fmt, *values))

        def read(address, fmt):
            return struct.unpack("<" + fmt, cpu.mem_read(address, struct.calcsize("<" + fmt)))

        write(frame + 8, "I", actor)
        write(actor + 0x10, "II", model, descriptor)
        write(actor + 0x186, "H", 0x3800)
        write(actor + 0x18d, "B", actor_type)
        write(model + 0x5c, "I", pose)
        write(descriptor + 10, "bb", 1, 2)
        write(descriptor + 0x104, "I", 0x4000 if tall else 0)
        write(pose + 48 + 36, "fff", 11, left, 13)
        write(pose + 96 + 36, "fff", 21, right, 23)
        cpu.reg_write(UC_X86_REG_EAX, actor)
        cpu.reg_write(UC_X86_REG_EBP, frame)
        cpu.reg_write(UC_X86_REG_ESP, frame - 8192)
        # Enter after the scalar argument evaluation. Stop before the sweep
        # or at the common return, whichever the original reaches first.
        for address in (0x42b0d0, 0x45ea56):
            cpu.mem_write(address, b"\xf4")
        cpu.emu_start(0x4538d7, 0, count=300)
        end = cpu.reg_read(UC_X86_REG_EIP) - 1
        flags, = read(actor + 0x186, "H")
        first = left <= right
        if abs(left - right) <= distance // 3:
            assert end == 0x45ea56 and flags == (0x1800 & ~(0x800 if first else 0x1000))
        else:
            assert end == 0x42b0d0 and flags == 0x1800
            x, y, z = (11, left, 13) if first else (21, right, 23)
            start = read(frame - 0x1010, "fff")
            target = read(frame - 0x1004, "fff")
            assert target == (x, y - distance, z)
            assert start == (x, y + 2, z)
            # Resume the original post-sweep code with each contact outcome.
            latch = 0x800 if first else 0x1000
            for previous in (0, latch, 0x1800):
                for contact in (0, 0x80000, 0x100000):
                    write(actor + 0x186, "H", previous)
                    write(frame - 0x1014, "I", contact)
                    write(0x5b1990, "I", 0x1234)
                    cpu.reg_write(UC_X86_REG_EBX, latch)
                    cpu.emu_start(0x453a6c, 0, count=100)
                    assert read(actor + 0x1cc, "I") == (0x1234,)
                    expected = previous & ~latch
                    if contact & 0x80000:
                        expected = previous | latch
                        if not previous & latch:
                            expected |= 0x2000
                    assert read(actor + 0x186, "H") == (expected,)
            return start[1] - y
        return None

    for tall, actor_type, distance in ((False, 0, 20), (True, 0, 30), (True, 8, 8), (False, 0x48, 40)):
        offsets = set()
        for delta in (-20, -11, -10, -7, -6, 0, 6, 7, 10, 11, 20):
            offset = run(100, 100 + delta, tall, actor_type, distance)
            if offset is not None:
                offsets.add(offset)
        assert len(offsets) == 1
        print(f"PASS sweep depth={distance} start_y_offset={offsets.pop()} cases=11")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
