"""Exercise the PC AIalert traversal and inspect recipient state at its two callbacks."""
import argparse
import hashlib
import random
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported reference executable')
    pe = pefile.PE(data=raw)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    image = pe.get_memory_mapped_image()
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    sender, player, first, last, target = [base + i * 1024 for i in range(5)]
    routine, stack, stop = base + 30000, base + 40000, base + 45000

    def put(addr, value):
        cpu.mem_write(addr, struct.pack('<I', value))

    def get(addr):
        return int.from_bytes(cpu.mem_read(addr, 4), 'little')

    calls = []

    def callback(uc, pc, size, user):
        sp = uc.reg_read(UC_X86_REG_ESP)
        arg = get(sp + 4)
        calls.append((pc, arg))
        if pc == 0x461460:
            assert get(sp + 8) == routine + 32
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, get(sp))

    for pc in (0x4b9850, 0x461460):
        cpu.hook_add(UC_HOOK_CODE, callback, begin=pc, end=pc)
    for case in range(256):
        cpu.mem_write(base, bytes(65536))
        cpu.mem_write(routine, struct.pack('<H', 20001))
        put(routine + 12, routine + 32)
        put(0x5d25a0, routine)
        put(0x715398, player)
        put(0x5d25b4, sender)
        selected = target if case & 64 else 0
        put(target + 0x17c, 0xfff1)
        for actor, following in zip([sender, player, first, last], [player, first, last, 0]):
            ai = actor + 8192
            put(actor + 0x258, ai)
            put(actor + 0x270, following)
            put(ai + 0x160, 4)
            put(ai + 0x20, 23)
            put(ai + 0xc, 17)
            put(ai + 0x18, 36)
        source_ai = sender + 8192
        put(source_ai + 0x168, 4)
        put(source_ai + 0x1c, selected)
        coords = struct.pack('<3fI', .25, -1.5, 700, 63)
        cpu.mem_write(source_ai + 0x24, coords)
        ai = first + 8192
        if case & 1:
            put(first + 0x258, 0)
        if case & 2:
            put(ai + 0x160, 8)
        if case & 4:
            put(ai + 0x1c, player)
        if case & 8:
            put(first + 0x194, 0x100)
        if case & 16:
            put(first + 0x188, 0x1000)
        if case & 32:
            cpu.mem_write(ai + 0x178, bytes([1]))
        if case & 128:
            put(ai + 0x17a, base + 25000)
        calls.clear()
        cpu.mem_write(stack, struct.pack('<III', stop, sender, 20001))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4bd340, stop, count=4000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        recipients = [last] if case & 31 else [first, last]
        assert calls == [(pc, actor) for actor in recipients for pc in (0x4b9850, 0x461460)]
        for actor in recipients:
            ai = actor + 8192
            assert get(ai + 0x1c) == selected
            assert get(ai + 0x20) == (0xfffffff1 if selected else 23)
            assert not get(ai + 0xc) and not get(ai + 0x18)
            assert bytes(cpu.mem_read(ai + 0x24, 16)) == coords
        expect_group = selected if first in recipients and case & 32 and case & 128 else 0
        assert get(base + 25008) == expect_group
    print('PASS 256 PC AIalert list walks, target copies, group writes and ordered update/script callbacks')

    rng = random.Random(0x4bd920)
    classes = [0, 4, 0x2000, 0x4000, 0x80000000, 0x80000004, 0x6004, 0xffffffff]
    for case in range(512):
        sender_class, allies = rng.choices(classes, k=2)
        put(sender + 0x258, sender + 8192)
        put(sender + 8192 + 0x160, sender_class)
        put(sender + 8192 + 0x168, allies)
        expected = 0
        for actor in (player, first, last):
            ai = actor + 8192
            other, hostile = rng.choices(classes, k=2)
            present = rng.randrange(4) != 0
            put(actor + 0x258, ai if present else 0)
            put(ai + 0x160, other)
            put(ai + 0x164, hostile)
            if present and (sender_class & ~0x6000) & other:
                expected += not (other & 0x80000000 and allies & hostile)
        cpu.mem_write(stack, struct.pack('<II', stop, sender))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4bd920, stop, count=4000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        assert cpu.reg_read(UC_X86_REG_EAX) == expected
    print('PASS 512 PC ally counts over the active character list, including player and hostile class variants')

    ai = sender + 8192
    timer = base + 27500
    put(sender + 0x220, timer)
    put(timer, 7)
    put(sender + 0x258, ai)
    for case in range(256):
        dx = [0, 99, 100, 101, -100, -101, 150, -150][case % 8]
        old = (150., 500., 680.)
        new = (old[0] + dx, old[1], old[2])
        cpu.mem_write(ai + 0x190, struct.pack('<3f', *old))
        cpu.mem_write(sender + 0x18, struct.pack('<3f', *new))
        put(ai + 0x19c, 47)
        put(sender + 8, 0x04000010)
        put(sender + 0x190, 29)
        due = bool(case & 8)
        put(timer + 4, 28 if due else 29)
        interval = (case >> 4) - 8
        cpu.mem_write(stack, struct.pack('<IIIi', stop, sender, 7, interval))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4b8d20, stop, count=5000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        reset = due and abs(dx) > 100
        assert get(ai + 0x19c) == (0 if reset else 47 + (interval if due else 0))
        assert bytes(cpu.mem_read(ai + 0x190, 12)) == struct.pack('<3f', *(new if reset else old))
        assert get(sender + 8) == 16
    print('PASS 256 PC scheduled movement checks, equality at 100 units, signed intervals and deferred samples')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
