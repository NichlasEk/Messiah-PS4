"""Compare the original camera portal branch with the native 3DX geometry test."""
import argparse
import ctypes as c
import hashlib
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EIP

Vec = c.c_float * 3


class Portal(c.Structure):
    _fields_ = [('vertices', Vec * 4), ('planes', (c.c_float * 4) * 5),
                ('destination', c.c_int16), ('object_id', c.c_int16)]


class Scene(c.Structure):
    _fields_ = [('data', c.c_void_p), ('size', c.c_size_t), ('geometry_end', c.c_size_t),
                ('palette_offset', c.c_size_t), ('mesh_count', c.c_uint32), ('texture_count', c.c_uint32),
                ('palette_count', c.c_uint32), ('meshes', c.c_void_p), ('textures', c.c_void_p)]


def check(exe, lib, paths):
    data = exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unexpected reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    portal, camera, sp = base, base+4096, base+32768
    cpu.mem_write(sp+0x2c, struct.pack('<I', camera+0x64))
    cpu.hook_add(UC_HOOK_CODE, lambda uc, *unused: uc.emu_stop(), begin=0x4214c2, end=0x4214c2)
    cpu.hook_add(UC_HOOK_CODE, lambda uc, *unused: uc.emu_stop(), begin=0x421521, end=0x421521)
    lib = c.CDLL(str(lib.resolve()))
    lib.messiah_3dx_portal.argtypes = [c.POINTER(Scene), c.c_size_t, c.POINTER(Portal)]
    lib.messiah_3dx_portal_crossed.argtypes = [c.POINTER(Portal), Vec, Vec]
    rng = random.Random(0x421360)
    totals = [0, 0]
    for path in paths:
        raw = path.read_bytes()
        buf = c.create_string_buffer(raw)
        scene = Scene(c.addressof(buf), len(raw))
        count, = struct.unpack_from('<H', raw, 22)
        for i in range(count):
            offset = 128+152*i
            cpu.mem_write(portal, raw[offset:offset+152])
            p = Portal()
            assert not lib.messiah_3dx_portal(c.byref(scene), i, c.byref(p))
            for j in range(100):
                center = [sum(v[k] for v in p.vertices)/4 for k in range(3)]
                origin = center if j < 8 else [n+rng.uniform(-500,500) for n in center]
                distance = (-20,-7,-6.9,0,6.9,7,7.1,20)[j] if j<8 else rng.uniform(-300,300)
                a = Vec(*(n-distance*d for n,d in zip(origin,p.planes[0])))
                b = Vec(*(n+distance*d for n,d in zip(origin,p.planes[0])))
                cpu.mem_write(camera+0x40, bytes(a))
                cpu.mem_write(camera+0x64, bytes(b))
                cpu.reg_write(UC_X86_REG_EBX, portal)
                cpu.reg_write(UC_X86_REG_EBP, camera)
                cpu.reg_write(UC_X86_REG_ESP, sp)
                cpu.emu_start(0x421360, 0x42148e, count=500)
                end = cpu.reg_read(UC_X86_REG_EIP)
                if end not in (0x42148e,0x4214c2,0x421521):
                    raise RuntimeError(hex(end))
                expected = int(end == 0x42148e)
                assert lib.messiah_3dx_portal_crossed(c.byref(p),a,b) == expected, (path.name,i,j)
                totals[expected] += 1
    assert all(totals)
    print(f"PASS {sum(totals)} PC versus native portal segments: {totals[1]} crossings, {totals[0]} rejected")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('library', type=Path)
    parser.add_argument('scenes', type=Path, nargs='+')
    args = parser.parse_args()
    check(args.exe, args.library, args.scenes)
