"""Run the original Call231 dispatcher with controlled navigation search outcomes."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unknown reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    actor, ai, room, route, node, operation, frame, stack = (base + n for n in (0, 4096, 8192, 10000, 12000, 14000, 32000, 50000))

    def word(addr, value):
        cpu.mem_write(addr, struct.pack("<I", value))

    def read(addr):
        return struct.unpack("<I", cpu.mem_read(addr, 4))[0]

    def hook(machine, address, size, data):
        sp = machine.reg_read(UC_X86_REG_ESP)
        calls.append(address)
        if address == 0x4b99d0:
            assert read(sp+4) == actor
            machine.reg_write(UC_X86_REG_EAX, 0)
        elif address == 0x4cf340:
            args = struct.unpack("<IIfIiII", machine.mem_read(sp+4, 28))
            assert args == (room, actor+0x18, 61.0, 0xabcd, script, 0, frame-0x1320)
            assert read(actor+0x15c) == 0
            machine.reg_write(UC_X86_REG_EAX, found)
        else:
            assert (read(sp+4), read(sp+8)) == (actor, frame-0x1320)
            word(actor+0x15c, route)
        machine.reg_write(UC_X86_REG_EIP, read(sp))
        machine.reg_write(UC_X86_REG_ESP, sp+4)

    for address in (0x4b99d0, 0x4cf340, 0x4b9a40):
        cpu.hook_add(UC_HOOK_CODE, hook, begin=address, end=address)
    for addr, value in ((frame+8,actor), (frame-0x3a8,operation), (actor+0x234,room), (actor+0x258,ai),
                        (ai+0x160,0xabcd), (route+4,node)):
        word(addr, value)
    cpu.mem_write(actor+0x19e, struct.pack("<H", 61))
    cases = 0
    for script in (-32768, -1, 0, 58, 32767):
        cpu.mem_write(operation+8, struct.pack("<h", script))
        for old in (0, route):
            for found in (0, 1):
                for flags in (0, 2):
                    calls = []
                    word(actor+0x194, 0x181001)
                    word(actor+0x15c, old)
                    word(ai+0x30, 123)
                    cpu.mem_write(node+14, bytes([flags]))
                    cpu.reg_write(UC_X86_REG_EBP, frame)
                    cpu.reg_write(UC_X86_REG_ESP, stack)
                    cpu.emu_start(0x458450, 0x45ea56, count=2000)
                    expected_calls = ([0x4b99d0] if old else []) + [0x4cf340] + ([0x4b9a40] if found else [])
                    assert cpu.reg_read(UC_X86_REG_EIP) == 0x45ea56 and calls == expected_calls
                    assert cpu.mem_read(ai+0x1a0, 2) == struct.pack("<h", script)
                    assert read(ai+0x30) == (0 if found else 123)
                    assert read(actor+0x194) == ((0x101001 if flags else 0x81001) if found else 0x181001)
                    cases += 1
    print(f"PASS {cases} original Call231 dispatch cases with navigation services supplied")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
