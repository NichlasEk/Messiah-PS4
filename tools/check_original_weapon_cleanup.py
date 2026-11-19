"""Run the original list cleanup against signed pickup IDs and competing types."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(path):
    data = path.read_bytes()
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
    items = [(123, 16), (123, 0), (117, 16), (123, 16), (123, 16), (-123, 16)]
    for limit in (-1, 0, 1, 5):
        counts, expected = {}, []
        for i, (item, kind) in enumerate(items):
            addr = base + 1024 * i
            cpu.mem_write(addr + 0x18d, bytes([kind]))
            cpu.mem_write(addr + 0x17e, struct.pack("<h", item))
            cpu.mem_write(addr + 0x270, struct.pack("<I", addr + 1024 if i + 1 < len(items) else 0))
            kept = counts.get(item, 0)
            if kind & 16 and kept > limit:
                expected.append(-item)
            else:
                expected.append(item)
                if kind & 16:
                    counts[item] = kept + 1
        cpu.mem_write(0x5d25b0, struct.pack("<I", base))
        cpu.mem_write(stack, struct.pack("<Ii", stop, limit))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4508f0, stop, count=3000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        actual = [struct.unpack("<h", cpu.mem_read(base + 1024*i + 0x17e, 2))[0] for i in range(len(items))]
        assert actual == expected
    print("PASS 24 original actor IDs after list cleanup across four limits")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
