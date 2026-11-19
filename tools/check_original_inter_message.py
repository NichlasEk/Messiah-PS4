"""Exercise the PC InterMessage clock and input branch without opening a window."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP


def verify(executable):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    sp = base+32768
    frequency = 3579545
    counter = frequency*10
    cpu.mem_write(base+0x414, struct.pack("<Q",frequency))
    cpu.mem_write(0x4ff630, struct.pack("<I",base+0x400))
    cpu.mem_write(0x4e8084, struct.pack("<I",base+32))
    cpu.mem_write(base+32, bytes.fromhex("b801000000c20400"))

    def sample(uc, address, size, context):
        arg = struct.unpack("<I",uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,4))[0]
        uc.mem_write(arg,struct.pack("<Q",counter))

    cpu.hook_add(UC_HOOK_CODE,sample,begin=base+32,end=base+32)
    cpu.reg_write(UC_X86_REG_ESP,sp)
    cpu.emu_start(0x457040,0x45ea56,count=2000)
    assert cpu.reg_read(UC_X86_REG_EIP)==0x45ea56
    assert struct.unpack("<Q",cpu.mem_read(0x5ce1c0,8))[0]==10000
    assert cpu.mem_read(0x716024,5)==bytes.fromhex("0100000001")
    assert cpu.mem_read(0x5b80a0,1)==b"\x01"
    cpu.mem_write(0x4fdb28,struct.pack("<I",1))
    cpu.mem_write(0x4fdf3c,struct.pack("<I",1))
    # Replace the tutorial renderer with RET. The time comparison and all input
    # checks below still execute the PC instructions for both panel types.
    cpu.mem_write(0x42ba40,bytes([0xc3]))
    for mode, milliseconds, key, pad, previous, mouse, old_mouse, expected in (
            (1,999,1,0,0,0,0,False),(1,1000,1,0,0,0,0,False),
            (1,1001,0,0,0,0,0,False),(1,1001,1,0,0,0,0,True),
            (1,1001,0,1,1,0,0,False),(1,1001,0,1,0,0,0,True),
            (1,1001,0,0,0,1,1,False),(1,1001,0,0,0,1,0,True),
            (0,799,1,0,0,0,0,False),(0,800,1,0,0,0,0,False),
            (0,801,1,0,0,0,0,True),(0,801,0,0,0,0,0,False)):
        cpu.mem_write(0x5b80a0,bytes([mode]))
        counter = frequency*10 + (milliseconds*frequency+999)//1000
        cpu.mem_write(0x4fe1a4,bytes(256))
        cpu.mem_write(0x4fe1a4+63,bytes([key]))
        cpu.mem_write(0x4fdf58,struct.pack("<II",pad,previous))
        cpu.mem_write(0x4fdf1c,bytes([mouse])+bytes(9)+bytes([old_mouse])+bytes(9))
        cpu.reg_write(UC_X86_REG_ESP,sp)
        cpu.reg_write(UC_X86_REG_EBP,sp+256)
        # Stop on the call target for a recognized input, or the no-input epilogue.
        def stop(uc,address,size,context):
            uc.emu_stop()
        hook=cpu.hook_add(UC_HOOK_CODE,stop,begin=0x42c6e0,end=0x42c6e0)
        try:
            cpu.emu_start(0x42c9e0,0x42c942,count=6000)
        finally:
            cpu.hook_del(hook)
        end=cpu.reg_read(UC_X86_REG_EIP)
        assert end in (0x42c6e0,0x42c942) and (end==0x42c6e0)==expected
        print(f"inter_message={mode} ms={milliseconds} key={key} pad={pad}/{previous} mouse={mouse}/{old_mouse} dismiss={int(expected)}")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    verify(parser.parse_args().executable)
