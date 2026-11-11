"""Compare sound delay admission to original x86, with manager-presence hook.

Runs 48a6b6 through admission/skip, stopping before selection or playback.
No original assets or machine code are exported.
"""
import argparse
import ctypes as c
import hashlib
import json
import struct
from pathlib import Path


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EBP,
                                  UC_X86_REG_EAX, UC_X86_REG_EDI,
                                  UC_X86_REG_ESI, UC_X86_REG_EIP)
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image) + 4095) & ~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    arena = 0x10000000
    u.mem_map(arena, 0x10000)
    frame, stack = arena + 0x8000, arena + 0x4000
    fn = c.CDLL(str(library.resolve())).messiah_sound_admit
    fn.argtypes = [c.POINTER(c.c_uint16), c.c_uint16, c.c_int, c.c_uint8]
    fn.restype = c.c_int
    result = None
    manager_calls = 0

    def hook(uc, address, size, context):
        nonlocal result, manager_calls
        if address == 0x419400:
            manager_calls += 1
            sp = uc.reg_read(UC_X86_REG_ESP)
            ret, sound_id = struct.unpack('<II', uc.mem_read(sp, 8))
            assert sound_id == 0
            uc.reg_write(UC_X86_REG_EAX, arena if active else 0)
            uc.reg_write(UC_X86_REG_ESP, sp + 8)  # thiscall ret 4
            uc.reg_write(UC_X86_REG_EIP, ret)
        else:
            result = int(address != 0x48a999)
            uc.emu_stop()

    for address in (0x419400, 0x48ab1f, 0x48a6da, 0x48a999):
        u.hook_add(UC_HOOK_CODE, hook, begin=address, end=address)
    comparisons = 0
    for countdown in range(65536):
        for active in (0, 1):
            force = (0, 1, 255)[countdown % 3]
            # Also test every countdown without forcing admission.
            for override in (0, force) if force else (0,):
                reload = (countdown * 31337 + 19) & 65535
                u.mem_write(0x717d50, struct.pack('<HH', reload, countdown))
                u.mem_write(frame + 0x24, bytes([override]))
                for reg, value in ((UC_X86_REG_ESP, stack),
                                   (UC_X86_REG_EBP, frame),
                                   (UC_X86_REG_EAX, 0),
                                   (UC_X86_REG_EDI, 0),
                                   (UC_X86_REG_ESI, 0x717c78)):
                    u.reg_write(reg, value)
                result = None
                u.emu_start(0x48a6b6, 0, count=100)
                assert result is not None
                expected = struct.unpack('<H', u.mem_read(0x717d52, 2))[0]
                native = c.c_uint16(countdown)
                status = fn(c.byref(native), reload, active, override)
                assert (status, native.value) == (result, expected), (
                    countdown, reload, active, override, status, result)
                comparisons += 1
    # Unknown manager state is never silently interpreted as not playing.
    for countdown, expected in ((0, 1), (1, 0), (32767, 0), (32768, -1), (65535, -1)):
        value = c.c_uint16(countdown)
        assert fn(c.byref(value), 123, -1, 0) == expected
        assert value.value == (123 if expected == 1 else countdown)
    assert fn(None, 0, 0, 0) == -1
    return {'result': 'PASS', 'comparisons': comparisons,
            'manager_calls': manager_calls,
            'scope': 'All uint16 countdowns; original delay gate with manager-presence hook. No manager, speech, selection or playback parity claim.'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    print(json.dumps(check(args.exe, args.library), indent=2))
