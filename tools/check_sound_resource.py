"""Compare native resource presence with original419400/4193c0 traversal.

Only the virtual active-list getter is hooked. Unique resource IDs model the
validated loaded catalog. List retirement timing is supplied, not recovered.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path
from check_sound_controls import Instance


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX,
                                  UC_X86_REG_ESP, UC_X86_REG_EIP)
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    data = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(data) + 4095) & ~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, data)
    arena = 0x10000000
    u.mem_map(arena, 0x10000)
    manager, vtable, sentinel = arena, arena + 128, arena + 256
    resources, buffers = arena + 1024, arena + 8192
    getter, stop, stack = arena + 30000, arena + 31000, arena + 50000

    def put(address, fmt, *values):
        u.mem_write(address, struct.pack('<' + fmt, *values))

    def hook(uc, address, size, context):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(sp, 4))[0]
        uc.reg_write(UC_X86_REG_EAX, buffers if active_count else 0)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    u.hook_add(UC_HOOK_CODE, hook, begin=getter, end=getter)
    put(manager, 'I', vtable)
    put(vtable + 24, 'I', getter)
    fn = c.CDLL(str(library.resolve())).messiah_sound_resource_present
    fn.argtypes = [c.POINTER(Instance), c.c_size_t, c.c_uint32]
    fn.restype = c.c_int
    rng = random.Random(0x419400)
    for case in range(8192):
        ids = rng.sample(range(32), rng.randrange(17))
        # Resource list has a sentinel which must never match its stored ID.
        put(manager + 8, 'I', sentinel if case % 3 else 0)
        put(sentinel + 56, 'I', resources if ids else sentinel)
        query = rng.randrange(33)
        put(sentinel + 72, 'I', query)
        for i, ident in enumerate(ids):
            at = resources + i * 128
            end = sentinel if case % 2 else 0
            put(at + 56, 'I', at + 128 if i + 1 < len(ids) else end)
            put(at + 72, 'I', ident)
        items = (Instance * 32)()
        active_count = 0
        for i in range(rng.randrange(33)):
            item = items[i]
            item.id = rng.choice(ids) if ids else 99
            item.started = rng.choice([0, 1, 1, 2])
            item.owner = rng.randrange(5)
            item.stopping = rng.randrange(2)
            if item.started == 1 and ids and case % 3:
                at = buffers + active_count * 64
                put(at + 16, 'I', resources + ids.index(item.id) * 128)
                active_count += 1
            else:
                item.started = 0
        for i in range(active_count):
            end = buffers if case % 2 else 0
            put(buffers + i * 64 + 4, 'I',
                buffers + (i + 1) * 64 if i + 1 < active_count else end)
        put(stack, 'II', stop, query)
        u.reg_write(UC_X86_REG_ESP, stack)
        u.reg_write(UC_X86_REG_ECX, manager)
        u.emu_start(0x419400, stop, count=10000)
        assert u.reg_read(UC_X86_REG_EIP) == stop
        expected = bool(u.reg_read(UC_X86_REG_EAX))
        actual = fn(items, 32, query)
        assert actual == expected, (case, query, actual, expected)
    assert fn(None, 1, 0) == -1
    assert fn(None, 0, 0) == 0
    return {'result': 'PASS', 'comparisons': 8192,
            'scope': 'Original resource lookup and active-buffer traversal with virtual list getter hook; unique IDs, sentinel/null/circular lists. No retirement timing or full backend parity claim.'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    print(json.dumps(check(args.exe, args.library), indent=2))
