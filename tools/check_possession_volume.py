"""Exercise the PC possession scan up to acceptance, including its model and facing checks."""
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

    put(0x5d25b4, 'I', host)
    put(host + 0x10, 'II', model, header)
    put(model + 0x4c, 'I', pose)
    put(host + 0x18c, 'B', 0x20)
    put(header + 0x36, 'HhH', 20, 10, 60)
    put(host + 0x19c, 'H', 50)
    put(bob + 0x19c, 'H', 10)
    put(host + 0x78, '9f', 1,0,0,0,1,0,0,0,1)
    # Bypass the PC debug print only. Stop before it makes any changes to actors.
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
        put(stack,'II',0x1000f000,bob)
        emu.reg_write(UC_X86_REG_ESP,stack)
        emu.reg_write(UC_X86_REG_FPCW,0x37f)
        # Both return and successful selection can terminate emulation here.
        emu.mem_write(0x1000f000,b'\xe9'+struct.pack('<i',0x44b7f3-0x1000f005))
        emu.emu_start(0x44b5e0,0x44b7f3,count=10000)
        assert emu.reg_read(UC_X86_REG_EIP) == 0x44b7f3
        captured = emu.reg_read(UC_X86_REG_ESP) != stack+4
        expected = (not dead and x*x+y*y+z*z < 60**2 and
                    sum((a-10*b)**2 for a,b in zip((x,y,z),up)) < 30**2 and angle < 60)
        assert captured == expected,(case,x,y,z,tilt,angle,dead,captured,expected)
        accepted += captured
    print(f'PASS 1024 original possession scans, {accepted} accepted, including rotated capture offset and sphere boundaries.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
