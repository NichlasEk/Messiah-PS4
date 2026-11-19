"""Exercise target refresh, target loss and scene residency in the original PC runtime."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor = 0x10000000
    target, ai, scene, command, stack, stop = (actor+n*4096 for n in range(1, 7))
    cpu.mem_map(actor, 32768)

    def write(addr, fmt, *values):
        cpu.mem_write(addr, struct.pack('<'+fmt, *values))

    def call(addr, *args):
        write(stack, 'I'*(len(args)+1), stop, *args)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(addr, stop, count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        return cpu.reg_read(UC_X86_REG_EAX)

    def query(number):
        return call(0x44e1f0, actor, command, number, 0, command+128)

    for present in (False, True):
        for goal in (0, target):
            write(actor+0x258, 'I', ai if present else 0)
            write(ai+0x1c, 'I', goal)
            for ticks in (0, 1, 257, 0x7fffffff, 0xffffffff):
                write(ai+0x18, 'I', ticks)
                assert query(203) == (ticks if present else 0)
                assert query(238) == int(present and not goal)
            if present:
                write(target+0x18, '3f', -2.5, 17, 6310)
                write(target+0x234, 'I', scene)
                old = bytes(cpu.mem_read(ai, 444))
                expected = bytearray(old)
                if goal:
                    expected[0x24:0x30] = expected[0x48:0x54] = struct.pack('<3f', -2.5, 17, 6310)
                    expected[0x30:0x34] = struct.pack('<I', scene)
                call(0x4b96a0, actor)
                assert bytes(cpu.mem_read(ai, 444)) == expected
    # The controlled player may differ from the actor executing the script.
    player_ai = ai+512
    write(0x715398, 'I', target)
    write(actor+0x258, 'I', ai)
    for routine in (0x4bcfd0, 0x4bd020):
        for player_has_ai in (False, True):
            write(target+0x258, 'I', player_ai if player_has_ai else 0)
            expected = {}
            for address, seed in ((ai,37),(player_ai,83)):
                data = bytes((seed+i)%256 for i in range(444))
                cpu.mem_write(address,data)
                expected[address] = bytearray(data)
            changed = ai if routine==0x4bd020 else (player_ai if player_has_ai else None)
            if changed:
                expected[changed][0x163] |= 0x80
                struct.pack_into('<i',expected[changed],0x164,-1)
                struct.pack_into('<i',expected[changed],0x14,-30)
            call(routine,actor)
            for address, data in expected.items():
                assert cpu.mem_read(address,444) == data
    print('PASS original player and actor hostility calls preserve all other AI fields')
    write(0x715320, 'I', scene)
    write(scene, 'H', 54)
    for enabled in (0, 1):
        for loaded in (0, 1):
            write(scene+0x16, 'BB', enabled, loaded)
            for operand in (0, 54, 63):
                write(command+12, 'f', operand)
                for q in (30, 113):
                    expected = 54 if operand == 54 and loaded and (q == 113 or enabled) else 0xfffffffe
                    assert query(q) == expected
    print('PASS original target timer, loss, refresh and numeric scene queries (present, absent, enabled, loaded)')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
