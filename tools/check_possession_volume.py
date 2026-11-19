"""Exercise the PC possession scan and body handover, including selection, AI state and Halo ownership."""
import argparse
import hashlib
import math
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW


def check(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    emu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    emu.mem_map(base, (len(image) + 4095) & ~4095)
    emu.mem_write(base, image)
    bob, host, model, header, pose, stack = [0x10000000 + i*4096 for i in range(6)]
    emu.mem_map(bob, 65536)

    def put(at, fmt, *values):
        emu.mem_write(at, struct.pack('<' + fmt, *values))

    ai, halo, halo_model, equipment = [bob + i*4096 for i in range(6,10)]

    def get(at, fmt='I'):
        return struct.unpack('<' + fmt, emu.mem_read(at, struct.calcsize('<' + fmt)))[0]

    put(host + 0x258, 'I', ai)
    put(halo + 0x10, 'I', halo_model)
    put(halo + 0x18d, 'B', 0x81)
    put(0x5d25b4, 'I', host)
    put(host + 0x10, 'II', model, header)
    put(model + 0x4c, 'I', pose)
    put(host + 0x18c, 'B', 0x20)
    put(header + 0x36, 'HhH', 20, 10, 60)
    put(host + 0x19c, 'H', 50)
    put(bob + 0x19c, 'H', 10)
    put(host + 0x78, '9f', 1,0,0,0,1,0,0,0,1)
    # Bypass the PC debug print only.
    emu.mem_write(0x4248f0, b'\xc3')
    rng = random.Random(0x44b5e0)
    accepted = 0
    for case in range(1024):
        y = (39,40,10,10)[case] if case < 4 else rng.randint(-65,65)
        x, z = (0,0) if case < 4 else (rng.randint(-25,25),rng.randint(-25,25))
        angle = (0,0,180,0)[case] if case < 4 else rng.choice((0,30,45,90,180))
        dead = case == 3
        tilt = 0 if case < 4 else rng.choice((0,90))
        up = (1,0,0) if tilt else (0,1,0)
        put(pose, '9f', 0,up[0],0,0,up[1],0,0,up[2],0)
        put(bob+0x18,'3f',x,y,z)
        put(bob+0x98,'f', math.cos(math.radians(angle)))
        put(host+0x194,'I',0x100 if dead else 0)
        has_halo = bool(case & 4)
        player = case & 1
        put(0x5ce2cc, 'I', bob)
        put(0x715398, 'I', bob)
        put(bob+0x17e, 'hH', 1439, 2 | player)
        put(host+0x180, 'H', 2)
        put(host+8, 'I', 0)
        put(bob+0x230, 'I', halo if has_halo else 0)
        put(host+0x230, 'I', equipment)
        put(halo+0x230, 'I', 0)
        put(halo+0x268, 'I', bob)
        put(halo_model+0x4c, 'I', bob+0x78)
        for offset in (4, 0x10, 0x1a4, 0x1a8):
            put(ai+offset, 'I', 7)
        put(stack,'II',0x1000f000,bob)
        emu.reg_write(UC_X86_REG_ESP,stack)
        emu.reg_write(UC_X86_REG_FPCW,0x37f)
        emu.emu_start(0x44b5e0,0x1000f000,count=10000)
        assert emu.reg_read(UC_X86_REG_EIP) == 0x1000f000
        captured = get(bob+0x17e,'h') == -1439
        expected = (not dead and x*x+y*y+z*z < 60**2 and
                    sum((a-10*b)**2 for a,b in zip((x,y,z),up)) < 30**2 and angle < 60)
        assert captured == expected,(case,x,y,z,tilt,angle,dead,captured,expected)
        selected = captured and player
        assert get(0x715398) == (host if selected else bob)
        assert get(0x5ce2cc) == (host if selected else bob)
        assert get(host+8) == (0x400000 if captured else 0)
        assert get(host+0x180,'H') == (1 if selected else 2)
        assert get(host+0x194) == (0x100 if dead else int(captured))
        assert get(ai+4) == (14 if captured else 7)
        for offset in (0x10, 0x1a4, 0x1a8):
            assert get(ai+offset) == (0 if captured else 7)
        moved = captured and has_halo
        assert get(host+0x230) == (halo if moved else equipment)
        assert get(bob+0x230) == (halo if has_halo and not moved else 0)
        assert get(halo+0x268) == (host if moved else bob)
        assert get(halo_model+0x4c) == (host if moved else bob)+0x78
        assert get(halo+0x230) == (equipment if moved else 0)
        accepted += captured
    print(f'PASS 1024 original possession scans, {accepted} accepted, including body selection, AI route reset, Halo binding and retained equipment.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
