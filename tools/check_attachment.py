"""Compare complete4479b0 attachment and real4465a0/441840 active-list removal.

No instruction hooks; excludes the unrecovered449c70 player-release branch.
Native rejects malformed/cyclic graphs separately instead of reproducing corruption.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path


class Actor(c.Structure):
    _fields_ = [(name, c.c_size_t) for name in
                ('attached', 'source', 'previous', 'next', 'orientation_source')] + [
                    ('state', c.c_uint32), ('mode', c.c_uint16), ('type', c.c_uint8),
                    ('rotation_delta', c.c_float * 3)]


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw); data = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(data) + 4095) & ~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, data)
    arena = 0x10000000; u.mem_map(arena, 65536)
    stack, stop = arena + 50000, arena + 60000
    absent = c.c_size_t(-1).value
    fn = c.CDLL(str(library.resolve())).messiah_attachment_apply
    fn.argtypes = [c.POINTER(Actor), c.c_size_t, c.POINTER(c.c_size_t),
                   c.c_size_t, c.c_size_t, c.c_int32, c.c_size_t, c.c_int32, c.c_size_t]
    def address(i): return 0 if i == absent else arena + i * 1024
    def put(at, fmt, *values): u.mem_write(at, struct.pack('<' + fmt, *values))
    rng = random.Random(0x4479b0)
    for case in range(8192):
        n = rng.randrange(2, 13); actors = (Actor * n)()
        parent, child = rng.sample(range(n), 2)
        mode = rng.choice([-2147483648, -65536, -32768, -1, 0, 1, 32768, 65536, 2147483647])
        player = rng.choice([absent, parent, child]); player_attachment = -1
        order = list(range(n)); rng.shuffle(order)
        lists = [[], []]
        for i in order:
            a = actors[i]
            a.attached = a.source = a.previous = a.next = absent
            a.orientation_source = rng.choice([absent, parent])
            a.state = rng.getrandbits(32); a.mode = rng.randrange(65536)
            a.type = rng.randrange(256)
            a.rotation_delta[:] = [rng.uniform(-100, 100) for _ in range(3)]
            lists[bool(a.type & 8)].append(i)
        # Optional preexisting child of parent, preserving insertion order.
        if n > 2 and case % 2:
            actors[parent].attached = next(i for i in range(n) if i not in (parent, child))
        heads = (c.c_size_t * 2)(*[x[0] if x else absent for x in lists])
        for seq in lists:
            for j, i in enumerate(seq):
                actors[i].previous = seq[j - 1] if j else absent
                actors[i].next = seq[j + 1] if j + 1 < len(seq) else absent
        before = []
        for i, a in enumerate(actors):
            record = bytearray(rng.randbytes(768))
            struct.pack_into('<I', record, 16, address(i) + 768)
            for name, offset in [('attached', 560), ('source', 616), ('previous', 620), ('next', 624)]:
                struct.pack_into('<I', record, offset, address(getattr(a, name)))
            struct.pack_into('<I', record, 404, a.state)
            struct.pack_into('<H', record, 548, a.mode)
            record[397] = a.type
            record[96:108] = bytes(a.rotation_delta)
            u.mem_write(address(i), bytes(record)); before.append(record)
            put(address(i) + 768 + 76, 'I',
                address(a.orientation_source) + 120 if a.orientation_source != absent else 0)
        put(0x5d25b0, 'II', address(heads[0]), address(heads[1]))
        put(0x715398, 'I', address(player)); put(0x4f89d0, 'i', player_attachment)
        put(stack, 'IIIi', stop, address(parent), address(child), mode)
        u.reg_write(UC_X86_REG_ESP, stack)
        u.emu_start(0x4479b0, stop, count=1000)
        assert u.reg_read(UC_X86_REG_EIP) == stop
        assert fn(actors, n, heads, parent, child, mode, player, player_attachment, n) == 0
        assert bytes(u.mem_read(0x5d25b0, 8)) == struct.pack('<II', address(heads[0]), address(heads[1]))
        for i, a in enumerate(actors):
            record = before[i]
            for name, offset in [('attached', 560), ('source', 616), ('previous', 620), ('next', 624)]:
                struct.pack_into('<I', record, offset, address(getattr(a, name)))
            struct.pack_into('<I', record, 404, a.state)
            struct.pack_into('<H', record, 548, a.mode)
            record[96:108] = bytes(a.rotation_delta)
            assert bytes(u.mem_read(address(i), 768)) == bytes(record), (case, i)
            expected = address(a.orientation_source) + 120 if a.orientation_source != absent else 0
            assert struct.unpack('<I', u.mem_read(address(i) + 844, 4))[0] == expected
    return {'result': 'PASS', 'comparisons': 8192,
            'scope': 'Unhooked original4479b0/4465a0/441840; actor bytes, model reference and list heads. Player-release449c70 branch excluded. Not full possession.'}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path); p.add_argument('library', type=Path)
    a = p.parse_args()
    print(json.dumps(check(a.exe, a.library), indent=2))
