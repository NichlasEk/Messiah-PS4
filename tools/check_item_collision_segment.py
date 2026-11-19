"""Exercise the PC item collision opcode with a controlled scene-query response."""
import argparse
import hashlib
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX


def check(exe):
    data = exe.read_bytes()
    assert hashlib.sha256(data).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    actor, op, payload, frame = (base + i for i in (0x400, 0x800, 0x900, 0xa000))

    def put(ptr, fmt, *values):
        cpu.mem_write(ptr, struct.pack('<' + fmt, *values))

    def get(ptr, fmt):
        return struct.unpack('<' + fmt, cpu.mem_read(ptr, struct.calcsize('<' + fmt)))

    def run(start, end):
        cpu.emu_start(start, end, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end

    put(frame + 8, 'I', actor)
    put(frame - 0x3a8, 'I', op)
    put(op, 'B', 27)
    put(op + 12, 'I', payload)
    put(actor + 0x234, 'I', 12345)
    put(actor + 0x18, '3f', 10, 20, 30)
    put(actor + 0x78, '9f', 0, 1, 0, -1, 0, 0, 0, 0, 1)
    cases = 0
    for kind in (0, 8, 16, 32, 48):
        for dy in (-70, 70):
            for contact in (0, 1, 34):
                put(actor + 0x18d, 'B', kind)
                put(actor + 0x1b8, 'h', -777)
                put(payload, '6f', 0, dy, 3, 0, -dy, -3)
                put(0x5b1940, 'I', 8)
                cpu.reg_write(UC_X86_REG_EBP, frame)
                cpu.reg_write(UC_X86_REG_ESP, frame - 0x3000)
                run(0x45b5b0, 0x42b0d0)
                sp = cpu.reg_read(UC_X86_REG_ESP)
                ret, result, scene, start, end, radius, iterations, kind_arg, flags = get(sp, '9I')
                assert (scene, radius, iterations, kind_arg) == (12345, 0, 1, 0)
                assert get(start, '3f') == (10 - dy, 20, 33)
                assert get(end, '3f') == (10 + dy, 20, 27)
                assert get(flags, 'I') == (0,)
                assert get(0x5b1940, 'I') == (8 | (256 if kind & 48 else 0),)
                put(flags, 'I', contact)
                put(0x5b1934, 'f', 4.25)
                put(0x5b1994, '3f', 1, 0, 0)
                for addr, value in [(0x5b19c4, 19), (0x5b19c8, 23), (0x5b1990, 31)]:
                    put(addr, 'I', value)
                cpu.reg_write(UC_X86_REG_ESP, sp + 4)
                run(ret, 0x45ea56)
                assert get(actor + 0x1c4, 'fII') == (4.25, contact, 31)
                assert get(actor + 0x1d4, 'II') == (23, 19)
                assert get(0x5b1940, 'I') == (0,)
                assert (get(actor + 0x1b8, 'h') == (-777,)) == (contact == 0)
                for mask in (0, 2, 32, 0xffffffff):
                    stack, stop = frame - 0x3000, base + 0xf000
                    put(stack, '6I', stop, actor, 0, 24, mask, base + 0x200)
                    cpu.reg_write(UC_X86_REG_ESP, stack)
                    run(0x44e1f0, stop)
                    assert cpu.reg_read(UC_X86_REG_EAX) == contact & mask
                cases += 1
    print(f'PASS {cases} PC literal-segment cases with injected scene responses')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    check(parser.parse_args().exe)
