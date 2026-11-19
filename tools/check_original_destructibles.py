"""Exercise the PC's stationary destructible classifier up to fragment creation."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unknown reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor = 0x10000000
    cpu.mem_map(actor, 65536)
    mesh, stack, stop = actor+4096, actor+32768, actor+60000
    types = {4: 10, 0x40: 34, 0x100: 16, 0x400: 2, 0x1000: 2, 0x800: 1, 0xc00: 4}
    position = struct.pack("<3f", 15, -7.25, 801)
    cpu.mem_write(actor+0x18, position)
    cases = 0
    for mask in (0x1944, 0x1d44):
        for kind, contact in types.items():
            if kind & mask != kind:
                continue
            for extra in (0, 1, 0x20, 0x200020):
                flags = kind | extra
                cpu.mem_write(actor+0x211, bytes([255]))
                cpu.mem_write(mesh+0xcc, struct.pack("<I", flags))
                cpu.mem_write(stack, struct.pack("<4I", stop, actor, mesh, mask))
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x449770, 0x4cbc00, count=1000)
                assert cpu.reg_read(UC_X86_REG_EIP) == 0x4cbc00
                assert cpu.mem_read(actor+0x211, 1) == bytes([contact])
                assert cpu.mem_read(mesh+0xcc, 4) == struct.pack("<I", flags | 0x100000)
                sp = cpu.reg_read(UC_X86_REG_ESP)
                obj, point, a, b, fragments, scale = struct.unpack("<5If", cpu.mem_read(sp+4, 24))
                if flags & 0x800:
                    assert (obj, b, fragments, scale) == (mesh, 0x43960000, 6, 100.0)
                    direction = struct.unpack('<3f', cpu.mem_read(a, 12))
                    assert direction == ((0, 80, 0) if contact == 4 else (15, -7.25, 801))
                else:
                    assert (obj, a, b, fragments, scale) == (mesh, 0, 0, 37, 3.0)
                assert cpu.mem_read(point, 12) == position
                cases += 1
    print(f"PASS {cases} stationary destructible contact and fragment request cases")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
