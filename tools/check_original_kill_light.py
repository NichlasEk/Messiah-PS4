"""Verify the PC KillLight selector and fade timer against owned light records."""
import argparse
import hashlib
import struct
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(executable):
    raw = executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1"
    image = pefile.PE(data=raw).get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x10000000
    cpu.mem_map(base, 65536)
    frame, actor, op, globals_, position = (base+n for n in (8192,12288,16384,20480,24576))
    lights = [base+32768+512*i for i in range(4)]
    templates = base+40960

    def write(address, fmt, *values):
        cpu.mem_write(address, struct.pack("<"+fmt,*values))

    removed = []
    def remove(emu, address, size, context):
        stack = emu.reg_read(UC_X86_REG_ESP)
        ret, light = struct.unpack("<II",emu.mem_read(stack,8))
        removed.append(light)
        emu.reg_write(UC_X86_REG_ESP,stack+4)
        emu.reg_write(UC_X86_REG_EIP,ret)
    cpu.hook_add(UC_HOOK_CODE,remove,begin=0x4cdf00,end=0x4cdf00)
    write(frame+8,"I",actor)
    write(frame-0x3a8,"I",op)
    write(0x5d25c8,"I",globals_)
    write(0x5ce328,"I",0)
    write(globals_+4,"I",position)
    write(position,"3f",1,2,3)
    write(op,"BBHIH",61,32,0,12,0)
    write(0x7febbc,"I",lights[0])
    for match in (False,True):
        for duration in (0,32,4.75,-2):
            write(op+16,"f",duration)
            removed.clear()
            for i,node in enumerate(lights):
                write(node+12,"3f",1,2,4 if i==1 else 3)
                write(node+0x198,"fIIII",1,7,8,templates+12*i,lights[i+1] if i+1<len(lights) else 0)
                write(templates+12*i+4,"I",12 if match and i else 23)
            cpu.reg_write(UC_X86_REG_EBP,frame)
            cpu.reg_write(UC_X86_REG_ESP,frame-4096)
            cpu.emu_start(0x45da70,0x45ea56,count=2000)
            assert cpu.reg_read(UC_X86_REG_EIP)==0x45ea56
            assert removed==([lights[2]] if match and duration==0 else [])
            for i,node in enumerate(lights):
                timers=struct.unpack("<fii",cpu.mem_read(node+0x198,12))
                assert timers==((0,int(duration),int(duration)) if match and duration and i==2 else (1,7,8))
    print("PASS PC KillLight first match, XYZ and template filtering, deletion and signed fade timers")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    check(parser.parse_args().executable)
