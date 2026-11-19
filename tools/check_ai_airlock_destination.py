"""Replay the empty public navigation search from City1's airlock to Johnson's room."""
import argparse
import hashlib
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from pathlib import Path


def verify(app):
    exe = (app / 'MessiahD3D.exe').read_bytes()
    assert hashlib.sha256(exe).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=exe)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    scene_files = {p.name.lower(): p for p in (app / 'pc/3dxprj').iterdir()}
    for i, name in enumerate(('s1r25.3dx', 's1r3.3dx')):
        scene = base + 4096 * i
        data = scene_files[name].read_bytes()
        count, = struct.unpack_from('<H', data, 36)
        model, table = scene + 512, scene + 1024
        offset = 128 + 152 * struct.unpack_from('<H', data, 22)[0]
        cpu.mem_write(scene + 23, bytes([1]))
        cpu.mem_write(scene + 28, struct.pack('<I', model))
        cpu.mem_write(model, data[:128])
        cpu.mem_write(model + 80, struct.pack('<I', table))
        groups = bytearray(data[offset:offset + 16 * count])
        # Nodes are deliberately unmapped. The source has no matching public group.
        for g in range(count):
            struct.pack_into('<I', groups, g * 16 + 12, 0xdead0000)
        cpu.mem_write(table, bytes(groups))
    cpu.mem_write(0x4248f0, b'\xc3')  # Console debug output
    begin, end, output, stack, stop = [base + offset for offset in (12288, 12304, 16384, 32768, 49152)]
    cpu.mem_write(begin, struct.pack('<3f', -672, 77, 2531))
    cpu.mem_write(end, struct.pack('<3f', -515.04, 35.58, 3766.04))
    cpu.mem_write(output, bytes([0xa5]) * 128)
    cpu.mem_write(stack, struct.pack('<7I', stop, base, begin, base + 4096, end, output, 0xffffffff))
    cpu.reg_write(UC_X86_REG_ESP, stack)
    cpu.emu_start(0x4cf870, stop, count=10000)
    assert cpu.reg_read(UC_X86_REG_EIP) == stop and cpu.reg_read(UC_X86_REG_EAX) == 0
    assert bytes(cpu.mem_read(output, 128)) == bytes([0xa5]) * 128
    print('PASS original 4cf870 found no route or output nodes from S1R25 to S1R3')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app', type=Path)
    verify(parser.parse_args().app)
