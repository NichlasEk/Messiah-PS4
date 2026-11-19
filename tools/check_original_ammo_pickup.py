"""Execute the original ammunition pickup after a successful visibility test."""
import argparse
import hashlib
import itertools
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP


def verify(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unknown executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    guard, gun, ammo, header, magazine, vector, matrix, stack, stop = (
        base+i for i in (0, 0x400, 0x800, 0x1000, 0x1400, 0x1800, 0x1900, 0xb000, 0xf000))

    def put(address, fmt, *values):
        cpu.mem_write(address, struct.pack('<'+fmt, *values))

    def get(address, fmt):
        return struct.unpack('<'+fmt, cpu.mem_read(address, struct.calcsize('<'+fmt)))

    count = accepted = 0
    for armed, actor_type, flags, category, current in itertools.product(
            (False, True), (8, 9), (0, 2), (5, 14), (0, 7, 10)):
        cpu.mem_write(base, bytes(0x2000))
        put(guard+0x18d, 'B', actor_type)
        put(guard+0x180, 'H', flags)
        put(guard+0x230, 'I', gun if armed else 0)
        put(gun+0x18d, 'B', 16)
        put(gun+0x14, 'I', header)
        put(gun+0x25c, 'I', magazine)
        put(magazine, 'hBB', current, category, 10)
        put(header+0x119, 'B', 5)
        put(ammo+0x18d, 'B', 144)
        put(ammo+0x14, 'I', header)
        put(header+13, 'B', 12)
        put(ammo+0x228, 'II', vector, matrix)
        cpu.mem_write(vector, b'x'*12)
        cpu.mem_write(matrix, b'y'*48)
        put(0x5d25b0, 'I', ammo)
        put(0x71451c, 'f', 0)
        put(0x714524, 'B', 17)
        put(stack+0xbc, 'I', stop)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.reg_write(UC_X86_REG_EBP, guard)
        cpu.reg_write(UC_X86_REG_ESI, ammo)
        cpu.reg_write(UC_X86_REG_EBX, 0x100)
        cpu.emu_start(0x44a3a7, stop, count=1000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        transfer = armed and actor_type != 8 and not flags and category != 14 and current < 10
        assert get(magazine, 'h') == (min(10, current+5) if transfer else current,)
        assert get(guard+0x186, 'H') == (2 if transfer else 0,)
        assert get(0x5d25b0, 'I') == (0 if transfer else ammo,)
        assert get(0x71451c, 'f') == (100 if transfer else 0,)
        assert get(0x714524, 'B') == (0 if transfer else 17,)
        assert get(vector, '3f') == (0, 0, 0)
        assert get(matrix, '12f') == (1,0,0,0,1,0,0,0,1,0,0,0)
        put(header+13, 'B', category)
        for query, expected in [(84, category), (86, get(magazine, 'h')[0])]:
            put(stack, '6I', stop, guard, 0, query, 0xffffffff, base+0xe000)
            cpu.reg_write(UC_X86_REG_ESP, stack)
            cpu.emu_start(0x44e1f0, stop, count=1000)
            assert cpu.reg_read(UC_X86_REG_EIP) == stop
            assert cpu.reg_read(UC_X86_REG_EAX) == (expected if armed else 0)
        count += 1
        accepted += int(transfer)
    for controlled, flags, mode in itertools.product((False,True),(0,2),(-1,12)):
        cpu.mem_write(base,bytes(0x2000))
        put(guard+0x180,'H',flags)
        put(gun+0x18d,'B',16)
        put(gun+0x10,'II',base+0x1a00,header)
        put(header+13,'B',14)
        put(gun+0x228,'II',vector,matrix)
        put(0x715398,'I',guard if controlled else 0)
        put(0x71451c,'f',0)
        put(0x5d25b0,'II',gun,0)
        put(stack+0xbc,'I',stop)
        put(stack+0xc4,'i',mode)
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.reg_write(UC_X86_REG_EBP,guard)
        cpu.reg_write(UC_X86_REG_ESI,gun)
        cpu.reg_write(UC_X86_REG_EBX,0x100)
        cpu.emu_start(0x44a3a7,stop,count=1500)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop
        assert get(guard+0x230,'I')==(gun,) and get(gun+0x268,'I')==(guard,)
        assert get(gun+0x224,'h')==(mode,) and get(0x5d25b0,'I')==(0,)
        assert get(guard+8,'I')==(0x800000,) and get(guard+0x180,'H')==(flags|128,)
        assert get(guard+0x186,'H')==(0 if flags else 1,)
        assert get(0x71451c,'f')==(100 if controlled else 0,)
    guard_ai,weapon_ai=base+0x3000,base+0x4000
    put(guard+0x258,'I',guard_ai)
    put(gun+0x258,'I',weapon_ai)
    for actor_class,allowed in ((0,0),(1,1),(1,2),(0xffffffff,0x80000000)):
        put(guard_ai+0x160,'I',actor_class)
        put(weapon_ai+0x168,'I',allowed)
        put(stack,'6I',stop,guard,0,240,0xffffffff,base+0xe000)
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.emu_start(0x44e1f0,stop,count=1000)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop
        assert cpu.reg_read(UC_X86_REG_EAX)==int(not (actor_class & allowed))
    print('PASS 4 PC queries of permitted weapon classes on an equipped actor')
    print('PASS 8 PC weapon pickups from ray success through attachment, active-list removal and flags')
    for attached, flags, category, delta in itertools.product((False,True),(0,2),(5,10,18),(-20,-1,15,32767)):
        cpu.mem_write(base,bytes(0x2000))
        put(ammo+0x18d,'B',32)
        put(ammo+0x268,'I',guard)
        put(guard+0x180,'H',flags)
        put(guard+0x230,'I',gun)
        put(gun+0x180,'H',flags)
        put(gun+0x18d,'B',16)
        put(gun+0x25c,'I',magazine)
        put(magazine,'hBB',9,category,10)
        put(stack,'4I',stop,ammo if attached else gun,0,delta & 0xffff)
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.emu_start(0x447ab0,stop,count=200)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop
        changed=category!=10 and (not flags or category>=18)
        value=((9+delta+32768)%65536)-32768 if changed else 9
        assert get(magazine,'h')==(max(0,min(10,value)),)
    print('PASS 48 PC ammo changes, owner flags, signed wrap, magazine bounds and attached weapons')
    print(f'PASS {count} PC ammo pickup cases, {accepted} transfers including clamping; zero respawn field')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    verify(parser.parse_args().exe)
