"""Observe the original D3D7 render-state calls for two 3DX face paths."""
import argparse
import hashlib
import itertools
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unrecognized original executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    stack, materials, device, vtable, setter = (base+i for i in (32768, 2048, 4096, 4352, 4608))

    def word(address, value):
        cpu.mem_write(address, struct.pack("<I", value))

    word(0x4fc318, device)
    word(device, vtable)
    word(vtable + 20*4, setter)
    cpu.mem_write(setter, b"\xc2\x0c\x00")  # D3D7 SetRenderState(this, state, value)
    calls = []

    def observe(emu, address, size, context):
        if address == setter:
            sp = emu.reg_read(UC_X86_REG_ESP)
            calls.append(struct.unpack("<III", emu.mem_read(sp+4, 12)))
        else:
            emu.emu_stop()

    cpu.hook_add(UC_HOOK_CODE, observe, begin=setter, end=setter)
    branches = ((0x484c51, 0xf0, 0x484c8d, 0x484cb6, 2),
                (0x484d61, 0xe8, 0x484d9d, 0x484dcd, 1))
    for _, _, draw, skip, _ in branches:
        for address in (draw, skip):
            cpu.hook_add(UC_HOOK_CODE, observe, begin=address, end=address)
    cases = 0
    for (start, local, draw, skip, ordinary), bits, previous in itertools.product(
            branches, itertools.product((0, 0x20, 0x40, 0x60), (0, 0x400), (0, 0x4000)), range(3)):
        flags = bits[0] | bits[1] | bits[2]
        word(stack + local, 24)
        cpu.mem_write(materials + 24 + 6, struct.pack("<H", flags))
        word(0x4eaa8c, previous)
        cpu.reg_write(UC_X86_REG_EBP, materials)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        calls.clear()
        cpu.emu_start(start, 0, count=150)
        skipped = bool(flags & 0x60 and not flags & 0x4000)
        assert cpu.reg_read(UC_X86_REG_EIP) == (skip if skipped else draw)
        mode = previous if skipped else 0 if flags & 0x400 else ordinary
        assert struct.unpack("<I", cpu.mem_read(0x4eaa8c, 4))[0] == mode
        expected = [] if mode == previous else [(device, 22, (1, 3, 2)[mode])]
        assert calls == expected
        cases += 1
    print(f"PASS {cases} original triangle/quad material cases, including cached D3D7 cull state")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    check(parser.parse_args().executable)
