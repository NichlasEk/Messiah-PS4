"""Exercise original owner-state gates for wCheckWeaponTarget."""
import argparse
import hashlib
import itertools
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_HOOK_CODE, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    equipment, owner, source, offset, stack, end = [base + n for n in (0, 2048, 4096, 4128, 32768, 49152)]
    frame, instruction, variables = base + 45056, base + 8192, base + 12288
    def word(address, value):
        cpu.mem_write(address, struct.pack('<I', value))
    word(frame + 8, equipment)
    word(frame - 0x3a8, instruction)
    word(0x5d25c8, variables)
    word(variables + 8 * 26 + 4, source)
    word(variables + 8 * 407 + 4, offset)
    for distance in (32767, -1, 0):
        op = struct.pack('<BBHIHh', 4, 0x50, 407, 55, 26, distance)
        cpu.mem_write(instruction, op)
        cpu.reg_write(UC_X86_REG_EBP, frame)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x4535e0, 0x492720, count=2000)
        sp = cpu.reg_read(UC_X86_REG_ESP)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x492720
        assert struct.unpack('<IIiI', cpu.mem_read(sp + 4, 16)) == (equipment, source, distance, offset)
    print('PASS original call 55 vector references, scalar sign and argument order')
    cases = 0
    # Stop the unrestricted branch at its first aim-matrix access.
    def active_branch(emu, address, size, unused):
        emu.emu_stop()
    gate_hook = cpu.hook_add(UC_HOOK_CODE, active_branch, begin=0x4927ae, end=0x4927ae)
    for attached, flags, state in itertools.product((False, True), (0, 0x200, 0x400, 0x600), (0, 0x80, 0x100, 0x180)):
        child = bytearray(0x274)
        parent = bytearray(0x274)
        struct.pack_into('<I', child, 0x268, owner if attached else 0)
        struct.pack_into('<I', parent, 0x188, flags)
        struct.pack_into('<I', parent, 0x194, state)
        cpu.mem_write(equipment, bytes(child))
        cpu.mem_write(owner, bytes(parent))
        cpu.mem_write(stack, struct.pack('<5I', end, equipment, source, 32767, offset))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x492720, end, count=256)
        skipped = attached and bool(flags & 0x400 or state & 0x100)
        assert cpu.reg_read(UC_X86_REG_EIP) == (end if skipped else 0x4927ae)
        assert cpu.mem_read(equipment, len(child)) == child
        assert cpu.mem_read(owner, len(parent)) == parent
        cases += 1
    print(f'PASS original equipment target owner gates in {cases} cases')
    cpu.hook_del(gate_hook)
    model, matrix, aim, header, reticle, item_ai, owner_ai = [base + n for n in
        (6144, 6400, 6656, 6912, 7168, 7424, 9216)]
    pack = struct.pack
    contact = base + 18432
    # 4b6669 visits only live, targetable actors in a nonzero contact slot.
    # AI+1c may still remember an actor in any of these cases.
    contacts = ((False, 0, 0, 0, 0), (True, 0, 8, 0, 0),
                (True, 1, 0, 0, 0), (True, 1, 8, 0x100, 0),
                (True, 1, 8, 0, 0x400), (True, 1, 8, 0, 0))
    for category, (remembered, kind, actor_type, state, flags) in itertools.product((2, 3, 10), contacts):
        cpu.mem_write(equipment, bytes(0x274))
        cpu.mem_write(owner, bytes(0x274))
        word(equipment + 0x268, owner)
        word(equipment + 0x10, model)
        word(model + 0x4c, matrix)
        word(equipment + 0x14, header)
        cpu.mem_write(header + 13, bytes([category]))
        word(equipment + 0x138, aim)
        word(equipment + 0x244, reticle)
        cpu.mem_write(reticle, bytes(16))
        word(equipment + 0x258, item_ai)
        word(owner + 0x258, owner_ai)
        word(owner_ai + 0x1c, contact if remembered else 0)
        word(owner_ai + 0xb8, int(remembered))
        word(owner_ai + 0xbc, contact)
        cpu.mem_write(owner_ai + 0xc0, bytes([kind]))
        cpu.mem_write(contact + 0x18d, bytes([actor_type]))
        cpu.mem_write(contact + 0x18, pack('<3f', 100, 200, 450))
        word(contact + 0x194, state)
        word(contact + 0x188, flags)
        cpu.mem_write(owner + 0x180, pack('<H', 0x92))
        for who in (equipment, owner):
            word(who + 0x188, 0x2000008)
            word(who + 0x23c, owner)
        cpu.mem_write(equipment + 0x186, pack('<H', 0x180))
        axes = (0., 1., 0., -1., 0., 0., 0., 0., 1.)
        cpu.mem_write(matrix, pack('<12f', *axes, 100, 200, 300))
        cpu.mem_write(equipment + 0x78, pack('<12f', *axes, 100, 200, 300))
        cpu.mem_write(offset, pack('<3f', 0, 70, -5))
        cpu.mem_write(stack, pack('<5I', end, equipment, source, 32767, offset))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(0x492720, end, count=20000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end
        assert struct.unpack('<12f', cpu.mem_read(aim, 48)) == (*axes, 30., 200., 295.)
        assert struct.unpack('<I', cpu.mem_read(owner + 0x138, 4))[0] == aim
        for who in (equipment, owner):
            assert struct.unpack('<I', cpu.mem_read(who + 0x188, 4))[0] == 0x2000000
            assert cpu.mem_read(who + 0x23c, 4) == bytes(4)
        flags = 0x100 if category in (3, 10) else 0
        assert cpu.mem_read(equipment + 0x186, 2) == pack('<H', flags)
        expected = bytes(16) if category in (3, 10) else pack('<BBhBBBBIf', 0, 255, 0, 2, 2, 255, 255, 0x40555555, 14)
        assert cpu.mem_read(reticle, 16) == expected
    print('PASS original no-target AI matrix, ownership, actor flags and reticle in 18 category/contact combinations')

    # Capture the winning actor just before the NPC owner comparison.
    cpu.mem_write(owner + 0x90, pack("<3f", 1, 0, 0))
    cpu.mem_write(owner + 0x18, pack("<3f", 100, 200, 300))
    cpu.hook_add(UC_HOOK_CODE, active_branch, begin=0x4b6705, end=0x4b6705)
    cpu.mem_write(owner_ai + 0xc0, bytes([1]))
    word(contact + 0x194, 0)
    word(contact + 0x188, 0)
    cases = 0
    for aperture in (1, 89, 91, 179, 181):
        for x, z, angle in ((-100, 300, 0), (100, 450, 90), (350, 300, 180), (100, 300, 180)):
            cpu.mem_write(item_ai + 0xac, pack('<h', aperture))
            cpu.mem_write(contact + 0x18, pack('<3f', x, 200, z))
            cpu.reg_write(UC_X86_REG_ESP, stack)
            cpu.mem_write(stack, pack('<5I', end, equipment, source, 32767, offset))
            cpu.ctl_flush_tb()
            cpu.emu_start(0x492720, end, count=20000)
            assert cpu.reg_read(UC_X86_REG_EIP) == 0x4b6705
            sp = cpu.reg_read(UC_X86_REG_ESP)
            chosen, = struct.unpack('<I', cpu.mem_read(sp + 0x128, 4))
            assert bool(chosen) == (angle <= aperture), (x, z, chosen, aperture)
            cases += 1
    print(f'PASS original NPC horizontal aim cone in {cases} cases')



if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
