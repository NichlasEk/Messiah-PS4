"""Run the PC room counter on corresponding active and queued actor records."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    data = executable.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported original executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    room, live, ai, queued, descriptor, header, stack = [base+i*4096 for i in range(1,8)]

    def store(address, fmt, *values):
        cpu.mem_write(address, struct.pack("<"+fmt, *values))

    store(0x5d25b4, "I", live)
    store(0x5d25b8, "I", queued)
    store(0x5d25a8, "I", descriptor)
    store(0x5d25ac, "I", header)
    store(live+0x234, "I", room)
    store(live+0x258, "I", ai)
    store(live+0x18f, "B", 3)
    store(ai+0x160, "I", 4)
    store(queued+0x46, "I", room)
    store(queued+0x3e, "I", 1451)
    store(descriptor+4, "Hh", 20, 1451)
    store(descriptor+12, "B", 3)
    store(header+4, "H", 20)
    store(header+8, "B", 8)
    store(header+0x104, "I", 4)
    saved = base + 8*4096
    cases = 0
    for active, saved_record, type_bits, saved_flags in (
        (1, 0, 8, 0), (0, 0, 8, 0), (0, saved, 8, 0),
        (0, saved, 8, 0x100), (0, saved, 0, 0),
    ):
        store(room+0x16, "B", active)
        store(queued+0x57, "I", saved_record)
        store(header+8, "B", type_bits)
        store(saved+0x20, "I", header)
        store(saved+0x19, "B", 3)
        store(saved+0x28, "I", saved_flags)
        for comparison, rank, passing in ((0,0,1), (1,3,1), (2,2,0), (3,3,0), (4,3,1), (5,2,1), (6,4,0)):
            for mask in (4, 8):
                store(stack, "6I", base, room, mask, comparison, rank, 0x100)
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x43f210, base, count=1000)
                assert cpu.reg_read(UC_X86_REG_EIP) == base
                counted = mask == 4 and type_bits == 8 and not saved_flags
                assert cpu.reg_read(UC_X86_REG_EAX) == (passing if counted else 0)
                cases += 1
    print(f"PASS {cases} PC actor counts for live, freshly queued and saved actors, including saved flag/type exclusions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
