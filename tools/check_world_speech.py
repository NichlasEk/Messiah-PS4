"""Compare original actor463020 chain countdown with native speech tick.

Executes the whole original linked-chain decrement without hooks. Does not
execute preceding actor physics, following frame scheduling, or possession.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path
from check_sound_speech import Speech


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EDX, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    data = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(data) + 4095) & ~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, data)
    arena = 0x10000000
    u.mem_map(arena, 65536)
    fn = c.CDLL(str(library.resolve())).messiah_sound_speech_tick
    fn.argtypes = [c.POINTER(Speech), c.c_uint]
    rng = random.Random(0x463020)
    actors_checked = 0
    for case in range(8192):
        count = 1 if case < 256 else rng.randrange(1, 33)
        slots = rng.sample(range(64), count)
        snapshots, states = [], []
        for i, slot in enumerate(slots):
            record = bytearray(rng.randbytes(768))
            countdown = case if case < 256 else rng.randrange(256)
            ident = rng.randrange(65536)
            struct.pack_into('<BH', record, 365, countdown, ident)
            struct.pack_into('<I', record, 560,
                             arena + slots[i + 1] * 768 if i + 1 < count else 0)
            u.mem_write(arena + slot * 768, bytes(record))
            snapshots.append(record)
            states.append(Speech(ident, countdown))
        u.reg_write(UC_X86_REG_EDX, arena + slots[0] * 768)
        u.emu_start(0x463020, 0x463058, count=1000)
        assert u.reg_read(UC_X86_REG_EIP) == 0x463058
        for slot, record, state in zip(slots, snapshots, states):
            fn(c.byref(state), 1)
            record[365] = state.countdown
            assert state.id == struct.unpack_from('<H', record, 366)[0]
            assert bytes(u.mem_read(arena + slot * 768, 768)) == bytes(record)
            actors_checked += 1
    return {'result': 'PASS', 'chains': 8192, 'actors': actors_checked,
            'scope': 'Unhooked original463020..463058 countdown over supplied actor230 chains, including unchanged surrounding bytes. No actor scheduling or possession proof.'}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('library', type=Path)
    a = p.parse_args()
    print(json.dumps(check(a.exe, a.library), indent=2))
