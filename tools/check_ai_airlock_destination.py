"""Exercise the original AI destination search with City1 room and navigation data."""
import argparse
import hashlib
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from pathlib import Path


def load_navigation(cpu, scene, data, nodes):
    count, = struct.unpack_from('<H', data, 36)
    model, table = scene + 512, scene + 1024
    offset = 128 + 152 * struct.unpack_from('<H', data, 22)[0]
    cpu.mem_write(scene + 23, bytes([1]))
    cpu.mem_write(scene + 28, struct.pack('<I', model))
    cpu.mem_write(model, data[:128])
    portals = scene + 2048
    cpu.mem_write(model + 92, struct.pack('<I', portals))
    for j in range(struct.unpack_from('<H', data, 22)[0]):
        address = portals + 152*j
        cpu.mem_write(address, data[128+152*j:280+152*j])
        cpu.mem_write(address + 148, struct.pack('<I', address + 152))
    cpu.mem_write(model + 80, struct.pack('<I', table))
    groups = bytearray(data[offset:offset + 16 * count])
    cursor = offset + 16*count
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
        load_navigation(cpu, scene, scene_files[name].read_bytes(), pool + i*65536)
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
    # Stage City1's entire room graph. Even with every room loaded, the
    # four-hop search between these two directly matching endpoints fails.
    scn = (app / 'pc/city1.scn').read_bytes()
    records = list(range(8, len(scn), 36))
    rooms = 0x20000000
    cpu.mem_map(rooms, len(records)*0x20000)
    by_name = {}
    for index, offset in enumerate(records):
        scene = rooms + index*0x20000
        name = scn[offset+4:offset+20].split(b'\0')[0].decode().lower()
        by_name[name] = scene
        cpu.mem_write(scene, scn[offset:offset+2])
        cpu.mem_write(0x715320 if not index else scene-0x20000+32, struct.pack('<I', scene))
        load_navigation(cpu, scene, scene_files[name].read_bytes(), scene+32768)
    destination = struct.pack('<3f', -1383, 702, 7421)
    cpu.mem_write(begin, struct.pack('<3f', -5810, 2571, 2218))
    cpu.mem_write(end, destination)
    cpu.mem_write(output, bytes([0xa5])*128)
    cpu.mem_write(stack, struct.pack('<7I', stop, by_name['s1r19.3dx'], begin,
                                     by_name['s1r4.3dx'], end, output, 0xffffffff))
    cpu.reg_write(UC_X86_REG_ESP, stack)
    cpu.emu_start(0x4cf870, stop, count=1000000)
    assert cpu.reg_read(UC_X86_REG_EIP)==stop and cpu.reg_read(UC_X86_REG_EAX)==1
    ptr, tail = struct.unpack('<II', cpu.mem_read(output, 8))
    assert tail==0 and bytes(cpu.mem_read(ptr, 20))==destination+struct.pack('<H6x', 130)
    # On its next replan the droid is outside all corridors. Supply collision
    # responses only, leaving the PC's three candidate selection and routing intact.
    probes = []
    def collision(emu, address, size, context):
        sp = emu.reg_read(UC_X86_REG_ESP)
        ret, _, scene, start, _, _, iterations, _, flags = struct.unpack('<9I', emu.mem_read(sp, 36))
        assert scene==by_name['s1r19.3dx'] and iterations==1
        probes.append(start)
        emu.mem_write(flags, struct.pack('<I', len(probes)<=blocked))
        emu.reg_write(UC_X86_REG_ESP, sp+4)
        emu.reg_write(UC_X86_REG_EIP, ret)
    cpu.hook_add(UC_HOOK_CODE, collision, begin=0x42b0d0, end=0x42b0d0)
    cpu.mem_write(begin, struct.pack('<3f', -5678.33, 2547.72, 2355.22))
    for blocked in range(4):
        probes.clear()
        cpu.mem_write(output, bytes([0xa5])*128)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4cf870, stop, count=1000000)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop and len(probes)==min(blocked+1, 3)
        assert cpu.reg_read(UC_X86_REG_EAX)==int(blocked<3)
        if blocked==3:
            assert bytes(cpu.mem_read(output, 128))==bytes([0xa5])*128
        else:
            ptr, tail = struct.unpack('<II', cpu.mem_read(output, 8))
            assert tail==0 and bytes(cpu.mem_read(ptr, 20))==destination+struct.pack('<H6x', 130)
    print('PASS S1R19 moving droid: 0 to 3 blocked visibility probes')
    print('PASS original S1R19 to S1R4: one destination node, radius 130')
    print('PASS original 4cf870 found no public route in either direction between S1R25 and S1R3')



if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app', type=Path)
    verify(parser.parse_args().app)
