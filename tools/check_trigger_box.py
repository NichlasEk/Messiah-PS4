"""Compare script call 133 against the original x86 dispatcher and trigger-box helper."""
import argparse
import ctypes
import hashlib
import itertools
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def compare(executable, library):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported game executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    arena = 0x10000000
    cpu.mem_map(arena, 65536)
    actor, table, vector, trigger, op, stack, frame = (arena+i*4096 for i in range(1,8))
    def put(at, fmt, *values):
        cpu.mem_write(at, struct.pack('<'+fmt, *values))
    put(actor+0x218, 'I', table)
    put(0x5d25c8, 'I', table+256)
    put(frame+8, 'I', actor)
    put(frame-0x3a8, 'I', op)
    native = ctypes.CDLL(str(library.resolve())).messiah_trigger_box_contains
    triple = ctypes.c_float*3
    native.argtypes = [ctypes.POINTER(ctypes.c_float)]*3
    native.restype = ctypes.c_int
    center = (300., -45., 122.)
    put(trigger+12, '3f', *center)
    count = 0
    for flags, selected, extent in itertools.product((0,0x10,0x40,0x50), (0,1),
                                                      ((50.,350.,50.), (0.,0.,0.), (-1.,2.,3.))):
        # Entries 0 and 1 are the output scalar and the vector reference.
        source = table + (256 if flags&0x10 else 0)
        dest = table + (256 if flags&0x40 else 0)
        put(source+8, 'HBBI', 0,2,0,vector)
        put(vector, '3f', *extent)
        put(0x5d2594, 'I', trigger if selected else 0)
        for axis, delta in itertools.product(range(3), (-1.,0.,1.)):
            for sign in (-1,1):
                position = list(center)
                position[axis] += sign*(extent[axis]+delta)
                put(actor+24, '3f', *position)
                put(dest, 'HBBf', 0,1,0,-123.)
                put(op, 'BBHIhhf', 4,flags,0,133,1,120,0.)
                cpu.reg_write(UC_X86_REG_EBP, frame)
                cpu.reg_write(UC_X86_REG_ESP, stack)
                cpu.emu_start(0x456450, 0x45ea56, count=1000)
                assert cpu.reg_read(UC_X86_REG_EIP)==0x45ea56
                result, = struct.unpack('<f', cpu.mem_read(dest+4,4))
                assert result == (native(triple(*position),triple(*center),triple(*extent)) if selected else 0)
                count += 1
    print(f'PASS TriggerBox: {count} PC dispatch comparisons, local/global output and vector, absent trigger, inclusive faces, nonzero second operand')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    parser.add_argument('library', type=Path)
    args = parser.parse_args()
    compare(args.executable, args.library)
