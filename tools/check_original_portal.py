"""Compare the original camera portal branch with the native 3DX geometry test."""
import argparse
import ctypes as c
import hashlib
import math
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_EDX

Vec = c.c_float * 3


class Portal(c.Structure):
    _fields_ = [('vertices', Vec * 4), ('planes', (c.c_float * 4) * 5),
                ('destination', c.c_int16), ('object_id', c.c_int16)]


class Scene(c.Structure):
    _fields_ = [('data', c.c_void_p), ('size', c.c_size_t), ('geometry_end', c.c_size_t),
                ('palette_offset', c.c_size_t), ('mesh_count', c.c_uint32), ('texture_count', c.c_uint32),
                ('palette_count', c.c_uint32), ('meshes', c.c_void_p), ('textures', c.c_void_p)]


def check_view(cpu, lib, portal, camera, sp, paths, visible):
    """Compare full-window proximity alone or the complete direct-room visibility decision."""
    skips = [(0x4223ff, 0x422404)]
    if visible:
        # Camera-local clip planes and the root room's centered screen bounds.
        for i, plane in enumerate(((1,0,1,0),(-1,0,1,0),(0,-1,.75,0),
                                   (0,1,.75,0),(0,0,1,-4))):
            cpu.mem_write(0x4fd8ec+16*i, struct.pack('<4f', *plane))
        cpu.mem_write(sp+0x22c, struct.pack('<4i', 300,400,-300,-400))
    else:
        skips.append((0x421963, 0x421a8f))
    for entry, resume in skips:
        cpu.hook_add(UC_HOOK_CODE, lambda uc, addr, size, target: uc.reg_write(UC_X86_REG_EIP, target),
                     user_data=resume, begin=entry, end=entry)
    for end in ((0x42192d, 0x421c20, 0x421d89) if visible else (0x42192d, 0x421c90)):
        cpu.hook_add(UC_HOOK_CODE, lambda uc, *unused: uc.emu_stop(), begin=end, end=end)
    cpu.mem_write(sp+0x240, bytes(cpu.mem_read(0x501390, 4)))
    matrix_type = c.c_float * 12
    lib.messiah_3dx_portal_near_view.argtypes = [c.POINTER(Portal), Vec, matrix_type, c.c_float]
    if visible:
        lib.messiah_3dx_portal_visible.argtypes = lib.messiah_3dx_portal_near_view.argtypes + [c.c_int, c.c_int]
    rng = random.Random(0x422370)
    results = [0, 0]
    for path in paths:
        raw = path.read_bytes()
        buf = c.create_string_buffer(raw)
        scene = Scene(c.addressof(buf), len(raw))
        for i in range(struct.unpack_from('<H', raw, 22)[0]):
            p = Portal()
            assert not lib.messiah_3dx_portal(c.byref(scene), i, c.byref(p))
            if p.destination == -1:
                continue
            center = [sum(v[k] for v in p.vertices)/4 for k in range(3)]
            offset = 128+152*i
            cpu.mem_write(portal, raw[offset:offset+152])
            for j in range(96 if visible else 48):
                d = (-201, -8, -7, 0, 8, 9, 10, 11, 199, 200, 201, 400)[j % 12]
                origin = Vec(*(v+d*n+(rng.uniform(-700,700) if j>=12 else 0)
                               for v,n in zip(center,p.planes[0])))
                sign = 1 if j % 2 else -1
                view = matrix_type(sign,0,0,0,1,0,0,0,sign,-sign*origin[0],-origin[1],-sign*origin[2])
                if j >= 48:
                    yaw, pitch = rng.uniform(-math.pi,math.pi), rng.uniform(-1.2,1.2)
                    cy, sy = math.cos(yaw), math.sin(yaw)
                    cp, spitch = math.cos(pitch), math.sin(pitch)
                    rotation = (cy,-sy*spitch,sy*cp, 0,cp,spitch, -sy,-cy*spitch,cy*cp)
                    translation = [-sum(origin[k]*rotation[3*k+axis] for k in range(3)) for axis in range(3)]
                    view = matrix_type(*rotation,*translation)
                cpu.mem_write(camera+0x40, bytes(origin))
                cpu.mem_write(camera+0xa8, struct.pack('<f', 400))
                cpu.mem_write(camera+0xb0, bytes(view))
                cpu.reg_write(UC_X86_REG_ESI, portal)
                cpu.reg_write(UC_X86_REG_EBP, camera)
                cpu.reg_write(UC_X86_REG_ESP, sp)
                cpu.emu_start(0x421884, 0x421b1f, count=20000)
                end = cpu.reg_read(UC_X86_REG_EIP)
                if end not in (0x421b1f, 0x42192d, 0x421c90, 0x421c20, 0x421d89):
                    raise RuntimeError(hex(end))
                expected = int(end in (0x421b1f, 0x421d89))
                if visible:
                    actual = lib.messiah_3dx_portal_visible(c.byref(p),origin,view,400,800,600)
                else:
                    actual = lib.messiah_3dx_portal_near_view(c.byref(p),origin,view,400)
                assert actual == expected, (path.name, i, j, actual, expected)
                results[expected] += 1
    assert all(results)
    print(f"PASS {sum(results)} PC versus native portal views: {results[1]} accepted, {results[0]} other")


def check(exe, lib, paths, near=False, actor=False, visible=False):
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
    if actor:
        lib.messiah_3dx_body_crossed.argtypes = [c.POINTER(Portal), Vec, Vec]
        for stop in (0x4228fc,0x42291a):
            cpu.hook_add(UC_HOOK_CODE, lambda uc,*unused: uc.emu_stop(), begin=stop,end=stop)
    if near or visible:
        return check_view(cpu, lib, portal, camera, sp, paths, visible)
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
                if actor:
                    cpu.reg_write(UC_X86_REG_EDX,portal)
                    cpu.reg_write(UC_X86_REG_EBX,camera+0x40)
                    cpu.reg_write(UC_X86_REG_EBP,camera+0x64)
                    cpu.emu_start(0x422710,0x4228d0,count=500)
                    end = cpu.reg_read(UC_X86_REG_EIP)
                    assert end in (0x4228d0,0x4228fc,0x42291a)
                    expected = int(end==0x4228d0)
                    assert lib.messiah_3dx_body_crossed(c.byref(p),a,b)==expected,(path.name,i,j)
                    totals[expected]+=1
                    continue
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
    parser.add_argument('--near', action='store_true')
    parser.add_argument('--actor', action='store_true')
    parser.add_argument('--visible', action='store_true')
    args = parser.parse_args()
    check(args.exe, args.library, args.scenes, args.near, args.actor, args.visible)
