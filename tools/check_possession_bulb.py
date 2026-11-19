"""Compare the recovered possession deformation with the original PC callbacks."""
import argparse
import hashlib
import math
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW


def f32(value):
    return struct.unpack('<f', struct.pack('<f', value))[0]


def check(path):
    raw = path.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    vm = Uc(UC_ARCH_X86, UC_MODE_32)
    vm.mem_map(0x400000, (len(image)+4095) & ~4095)
    vm.mem_write(0x400000, image)
    actor, record, model, first, second, stack, end = [0x10000000 + i*4096 for i in range(7)]
    vm.mem_map(actor, 7*4096)
    vm.reg_write(UC_X86_REG_FPCW, 0x37f)
    # The terminal callback removes a heap record. The pose is still drawn on that tick.
    vm.mem_write(0x4c8b60, b'\xc3')
    vm.mem_write(model+0x1c, struct.pack('<H', 9))
    vm.mem_write(record, struct.pack('<Hfi', 1, 0.1, 120))

    def invoke(address, *args):
        vm.mem_write(stack, struct.pack('<'+'I'*(len(args)+1), end, *args))
        vm.reg_write(UC_X86_REG_ESP, stack)
        vm.emu_start(address, end, count=16000)
        assert vm.reg_read(UC_X86_REG_EIP) == end

    phase, base, amplitude = 0, f32(0.7), f32(0.3)
    original = tuple(f32((i-46)/7) for i in range(108))
    packed = struct.pack('<108f', *original)
    worst = 0
    for remaining in range(119,-1,-1):
        invoke(0x4c8510, actor, record)
        phase = f32(phase + f32(0.15))
        if 0 < remaining < 30:
            ratio = remaining*f32(1/30)
            base = f32(1-ratio+base*ratio)
            amplitude = f32(amplitude*ratio)
        assert struct.unpack('<i',vm.mem_read(record+6,4))[0] == remaining
        assert struct.unpack('<I',vm.mem_read(actor+0x1e4,4))[0] == 0x4717b0
        vm.mem_write(first, packed)
        vm.mem_write(second, packed)
        invoke(0x4717b0,model,0,first,second)
        assert vm.mem_read(first,len(packed)) == vm.mem_read(second,len(packed))
        observed = struct.unpack('<108f',vm.mem_read(first,len(packed)))
        angle = phase
        for node in range(9):
            scale = (base+(1+math.cos(angle))*amplitude) if node not in (0,3) else 1
            for j in range(12):
                index = node*12+j
                expected = f32(original[index]*(scale if j<9 else 1))
                worst = max(worst, abs(observed[index]-expected))
            if node not in (0,3):
                angle += f32(0.8)
    assert worst < 0.000002, worst
    print(f'PASS 120 PC callback ticks, nine nodes and both matrix buffers, max error {worst:g}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('executable', type=Path)
    check(parser.parse_args().executable)
