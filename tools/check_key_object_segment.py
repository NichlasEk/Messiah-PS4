"""Exercise the original KeyObjActiveSegment routine with linked trigger records."""
import argparse
import hashlib
import itertools
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def verify(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    code = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(code) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, code)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    stack, stop = base + 32768, base + 40000
    nodes = [base + i * 1024 for i in range(4)]
    cases = 0
    for selected, root_track, middle_track, flags, (first, last) in itertools.product(
            (False, True), (False, True), (False, True), range(8),
            ((0, 40), (9, 2), (0x1234, 0xffffffff))):
        cpu.mem_write(0x5d2594, struct.pack('<I', nodes[0] if selected else 0))
        active = selected and root_track
        expected = []
        for i, node in enumerate(nodes):
            mesh, track = node + 128, node + 512
            present = (i != 0 or root_track) and (i != 1 or middle_track)
            linked = i == 0 or bool(flags & (1 << (i - 1)))
            active = active and linked
            cpu.mem_write(node + 42, struct.pack('<H', 2 if linked else 0))
            cpu.mem_write(node + 56, struct.pack('<I', mesh))
            cpu.mem_write(mesh + 228, struct.pack('<I', track if present else 0))
            cpu.mem_write(node + 64, struct.pack('<I', nodes[i + 1] if i < 3 else 0))
            cpu.mem_write(track, bytes([0xa5]) * 44)
            record = bytearray([0xa5]) * 44
            if active and present:
                record[20:22] = bytes((first & 255, last & 255))
            expected.append(record)
        cpu.mem_write(stack, struct.pack('<4I', stop, 0, first, last))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x44d0b0, stop, count=256)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        assert all(cpu.mem_read(node + 512, 44) == record for node, record in zip(nodes, expected))
        cases += 1
    print(f'PASS original KeyObjActiveSegment, {cases} cases covering complete animation records')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    verify(parser.parse_args().executable)
