"""Run the PC display-message insertion routine on the City1 ringing sequence."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

def verify(path):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)
    stack = 0x10001000
    stop = stack + 512
    message = stop + 64
    cpu.mem_map(stack - 4096, 8192)
    cpu.mem_write(0x4fdb50, bytes(4))

    def call(address, arguments):
        cpu.mem_write(stack, struct.pack("<I", stop) + arguments)
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(address, stop, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
        assert cpu.reg_read(UC_X86_REG_ESP) == stack + 4

    def insert(row, duration, text):
        cpu.mem_write(message, text + bytes(1))
        call(0x43e830, struct.pack("<ffIII", row, duration, message, 0, 0))

    def rows():
        duration = struct.unpack("<64i", cpu.mem_read(0x5ce370, 256))
        height = struct.unpack("<64i", cpu.mem_read(0x5ce470, 256))
        return [(y, t, bytes(cpu.mem_read(0x5d0570 + i*128, 128)).split(bytes(1))[0])
                for i, (y, t) in enumerate(zip(height, duration)) if t]

    call(0x43e700, b"")
    insert(80, 2, b"A")
    insert(90, 2, b"B")
    assert rows() == [(80, 2, b"A"), (90, 2, b"B")]
    insert(80, 5, b"C")
    assert rows()[0] == (80, 2, b"A")
    insert(80, 2, b"C")
    assert rows() == [(80, 2, b"C"), (90, 2, b"B")]
    insert(170, 851, b"D")
    assert rows()[2] == (330, 851, b"D")
    call(0x43e700, b"")
    assert rows() == []
    print("PASS original display insertion, same-row update, duration filter, high row and clear")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    verify(parser.parse_args().executable)
