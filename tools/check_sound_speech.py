"""Original sound duration prefix and speech state transitions vs native code.

Speech stop call is hooked; duration stops before backend update. No full-frame
scheduler or backend-lifetime equivalence is asserted.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path


class Speech(c.Structure):
    _fields_ = [('id', c.c_uint16), ('countdown', c.c_uint8)]


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EBP,
                                  UC_X86_REG_ESI, UC_X86_REG_EDI,
                                  UC_X86_REG_EAX, UC_X86_REG_EIP)
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    data = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(data) + 4095) & ~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, data)
    arena = 0x10000000
    u.mem_map(arena, 65536)
    actor, sound, frame, stack = arena, arena + 4096, arena + 32768, arena + 49152
    lib = c.CDLL(str(library.resolve()))
    duration = lib.messiah_sound_duration
    duration.argtypes = [c.POINTER(c.c_uint16), c.POINTER(c.c_uint8),
                         c.POINTER(c.c_uint8), c.c_uint]
    override = lib.messiah_sound_speech_override
    override.argtypes = [c.POINTER(Speech), c.c_uint8, c.c_uint32,
                         c.POINTER(c.c_uint16)]
    commit = lib.messiah_sound_speech_commit
    commit.argtypes = [c.POINTER(Speech), c.c_uint8, c.c_uint32, c.c_uint16]
    commit.restype = c.c_uint16

    def put(at, fmt, *values):
        u.mem_write(at, struct.pack('<' + fmt, *values))

    def registers():
        for reg, value in ((UC_X86_REG_EBP, frame), (UC_X86_REG_ESP, stack),
                           (UC_X86_REG_ESI, sound), (UC_X86_REG_EDI, 0)):
            u.reg_write(reg, value)

    stopped = []
    backend_stops = []

    def hook(uc, address, size, context):
        if address == 0x48b050:
            # Spatial coordinate/start/update stage excluded; buffer is already
            # started and remains playing. Test the subsequent stop decision.
            uc.reg_write(UC_X86_REG_EIP, 0x48b201)
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        if address in (0x41a8b0, 0x41ad00, 0x41ad50):
            ret = struct.unpack('<I', uc.mem_read(sp, 4))[0]
            if address == 0x41ad50:
                backend_stops.append(1)
            uc.reg_write(UC_X86_REG_EAX, 0)  # active buffer, not finished
            uc.reg_write(UC_X86_REG_ESP, sp + (8 if address == 0x41a8b0 else 4))
            uc.reg_write(UC_X86_REG_EIP, ret)
            return
        ret, ident, owner, attachment = struct.unpack('<IIII', uc.mem_read(sp, 16))
        stopped.append((ident, owner, attachment))
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    u.hook_add(UC_HOOK_CODE, hook, begin=0x48a400, end=0x48a400)
    for address in (0x48b050, 0x41a8b0, 0x41ad00, 0x41ad50):
        u.hook_add(UC_HOOK_CODE, hook, begin=address, end=address)
    for value in range(65536):
        loop, stopping = value % 3, (value // 3) % 3
        put(sound + 202, 'H', value)
        put(sound + 196, 'B', loop)
        put(sound + 223, 'B', stopping)
        registers()
        u.emu_start(0x48ada0, 0x48adc3, count=100)
        remaining, native_loop, native_stop = c.c_uint16(value), c.c_uint8(loop), c.c_uint8(stopping)
        assert duration(c.byref(remaining), c.byref(native_loop), c.byref(native_stop), 1) == (value == 1)
        assert remaining.value == struct.unpack('<H', u.mem_read(sound + 202, 2))[0]
        assert native_loop.value == u.mem_read(sound + 196, 1)[0]
        assert native_stop.value == u.mem_read(sound + 223, 1)[0]
    # Expiration stops spatial buffers, but the nonspatial branch only updates
    # metadata and continues its existing playback. Do not invent a stop there.
    for spatial in (0, 1, 2, 255):
        put(sound + 140, 'I', 0)
        put(sound + 196, 'BB', 0, spatial)
        put(sound + 222, 'BB', 1, 1)
        put(sound + 256, 'I', 1234)
        registers()
        backend_stops.clear()
        u.emu_start(0x48af40, 0x48addf, count=500)
        assert bool(backend_stops) == (spatial == 1)
    rng = random.Random(0x48a706)
    for case in range(8192):
        ident, countdown = rng.randrange(65536), rng.randrange(256)
        previous = rng.choice([ident, rng.randrange(1 << 32)])
        selected, reload = rng.randrange(1 << 32), rng.randrange(65536)
        flag, present = rng.choice([0, 1, 2, 255]), rng.randrange(2)
        delay = rng.randrange(65536)
        put(actor + 365, 'BH', countdown, ident)
        put(frame + 16, 'I', actor if present else 0)
        put(0x717c78 + 123, 'B', flag)
        put(0x717c78 + 136, 'I', previous)
        put(0x717c78 + 218, 'H', delay)
        registers()
        u.emu_start(0x48a67d, 0x48a6b6, count=100)
        state, native_delay = Speech(ident, countdown), c.c_uint16(delay)
        state_ptr = c.byref(state) if present else None
        override(state_ptr, flag, previous, c.byref(native_delay))
        assert native_delay.value == struct.unpack('<H', u.mem_read(0x717c78 + 218, 2))[0]
        put(sound + 123, 'B', flag)
        put(sound + 140, 'I', selected)
        put(sound + 216, 'H', reload)
        put(frame - 16, 'I', actor if present else 0)
        registers()
        stopped.clear()
        u.emu_start(0x48a6e9, 0x48a723, count=100)
        old = commit(state_ptr, flag, selected, reload)
        assert stopped == ([(old, actor, 0)] if old else [])
        expected_count, expected_id = struct.unpack('<BH', u.mem_read(actor + 365, 3))
        assert (state.id, state.countdown) == (expected_id, expected_count)
    # Multi-tick calls reach the same first zero; zero disables the timer.
    for value, ticks, expected in [(0, 999999, 0), (65535, 65534, 1),
                                    (65535, 65535, 0), (32768, 32768, 0), (3, 0, 3)]:
        remaining, loop, stopping = c.c_uint16(value), c.c_uint8(1), c.c_uint8(0)
        rc = duration(c.byref(remaining), c.byref(loop), c.byref(stopping), ticks)
        assert remaining.value == expected
        assert rc == bool(value and ticks >= value)
    return {'result': 'PASS', 'duration_comparisons': 65536,
            'speech_transition_comparisons': 8192,
            'expiry_backend_branch_cases': 4,
            'scope': 'Original duration prefix and speech override/replacement state; terminal stop hooked. Explicit ticks; no whole-frame/backend timing proof.'}


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe', type=Path)
    p.add_argument('library', type=Path)
    a = p.parse_args()
    print(json.dumps(check(a.exe, a.library), indent=2))
