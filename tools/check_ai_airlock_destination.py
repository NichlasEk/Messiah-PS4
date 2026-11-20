"""Replay the empty public navigation search between City1's airlock and Johnson's room."""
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
    pool = base + 65536
    cpu.mem_map(pool, 131072)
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
        cursor = offset + 16*count
        nodes = pool + i*65536
        links = nodes + 32768
        first = 0
        for g in range(count):
            amount, = struct.unpack_from('<H', groups, 16*g)
            flags, = struct.unpack_from('<H', groups, 16*g+8)
            struct.pack_into('<I', groups, 16*g+12, nodes+first*28)
            records = cursor
            cursor += amount*28
            for j in range(amount):
                record = bytearray(data[records+j*28:records+(j+1)*28])
                struct.pack_into('<II', record, 20, links, 0)
                cpu.mem_write(nodes+(first+j)*28, bytes(record))
                for child in struct.unpack_from('<'+'I'*record[18], data, cursor):
                    cpu.mem_write(links, struct.pack('<I', nodes+child*28))
                    links += 4
                cursor += 4*record[18] + (280 if flags&1 else 0)
            first += amount
        assert first*28 < 32768 and links <= nodes+65536
        cpu.mem_write(table, bytes(groups))
    cpu.mem_write(0x4248f0, b'\xc3')  # Console debug output
    begin, end, output, stack, stop = [base + offset for offset in (12288, 12304, 16384, 32768, 49152)]
    for src, dst, a, b in (
            (base, base+4096, (-672,77,2531), (-515.04,35.58,3766.04)),
            (base+4096, base, (-744.807,73.175,4872.81), (-452.179,156,2812.97))):
        cpu.mem_write(begin, struct.pack('<3f', *a))
        cpu.mem_write(end, struct.pack('<3f', *b))
        cpu.mem_write(output, bytes([0xa5])*128)
        cpu.mem_write(stack, struct.pack('<7I',stop,src,begin,dst,end,output,0xffffffff))
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.emu_start(0x4cf870,stop,count=1000000)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop and cpu.reg_read(UC_X86_REG_EAX)==0
        assert bytes(cpu.mem_read(output,128))==bytes([0xa5])*128
    print('PASS original 4cf870 found no public route in either direction between S1R25 and S1R3')



if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app', type=Path)
    verify(parser.parse_args().app)
