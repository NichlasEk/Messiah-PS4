"""Exercise the PC's activation-request lifetime, sample slots and button completion."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def check(path):
    raw = path.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unrecognized executable")
    image = pefile.PE(data=raw).get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)
    base = 0x11000000
    cpu.mem_map(base, 65536)
    actor, request, trigger, mesh, animation, label, stack, stop = (base+i*4096 for i in range(8))
    allocate, release = stop+16, stop+32
    observed = []
    def word(address, value):
        cpu.mem_write(address, struct.pack("<I", value))
    def read(address):
        return struct.unpack("<I", cpu.mem_read(address, 4))[0]
    def run(address, *args):
        cpu.mem_write(stack, struct.pack("<"+"I"*(1+len(args)), stop, *args))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(address, stop, count=2000)
        assert cpu.reg_read(UC_X86_REG_EIP) == stop
    def hook(uc, address, size, data):
        if address not in (allocate, release, 0x48dca0, 0x48a630, 0x43f1c0):
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = struct.unpack("<8I", uc.mem_read(sp+4, 32))
        if address == allocate:
            assert args[0] == 20
            uc.reg_write(UC_X86_REG_EAX, request)
        elif address == release:
            observed.append(("free", args[0]))
        elif address == 0x48dca0:
            observed.append(("message", *args[:5]))
        elif address == 0x48a630:
            observed.append(("sound", args[0], args[1], args[2], args[3], args[6]))
        else:
            observed.append(("chain", args[0], args[1]&0xffff, args[2]&255, args[3]&255))
        uc.reg_write(UC_X86_REG_EIP, read(sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)
    cpu.hook_add(UC_HOOK_CODE, hook)
    word(0x4fda64, allocate)
    word(0x4fda6c, release)
    word(0x5d2594, trigger)
    word(trigger+0x38, mesh)
    word(mesh+0xe4, animation)
    word(0x4eab24, 1)
    cases = 0
    for mode in (0, 1, 2):
        for target in (-1, 4, 12):
            for selected in (False, True):
                for sample_pair in ((65535,65535),(341,65535),(13,26),(0,26),(13,0)):
                    # A position-only trigger can still emit a sound with the activating actor.
                    for attachment in ((0, mesh) if mode == 0 else (mesh,)):
                        word(trigger+0x38, attachment)
                        observed.clear()
                        word(0x715398, actor if selected else 0)
                        word(actor+8, 0xffffffff)
                        word(actor+0x188, 0x1234)
                        word(actor+0x238, request)
                        cpu.mem_write(animation, bytes(64))
                        cpu.mem_write(animation+30, struct.pack("<H", 9))
                        run(0x449410, actor, label, target&65535, mode)
                        assert read(actor+8) == 0xffffbfff and read(actor+0x188) == 0x1a34
                        assert read(actor+0x238) == request
                        assert struct.unpack("<IhHIIHH", cpu.mem_read(request,20)) == (label,target,mode,0,trigger,65535,65535)
                        run(0x4494a0, actor, *sample_pair)
                        assert struct.unpack("<HH", cpu.mem_read(request+16,4)) == sample_pair
                        run(0x449500, actor)
                        expected = [("free",request)]
                        if selected:
                            expected.append(("message",100,100,label,250,0x41200000))
                        if mode:
                            frame = 32000 if mode==1 or target<0 else target
                            direction = 255 if mode==2 and 0<=target<9 else 1
                            expected.append(("chain",0,frame,direction,1))
                            assert cpu.mem_read(animation,1)==b'\x01' and cpu.mem_read(animation+2,1)==bytes([direction])
                        expected.extend(("sound",s,trigger+12,actor,100,attachment) for s in sample_pair if s not in (0,65535))
                        expected.append(("free",request))
                        assert observed == expected, (mode,target,observed,expected)
                        assert read(actor+0x238)==0 and read(actor+0x188)==0x1234
                        cases += 1
    print(f"PASS {cases} original activation requests, including frame selection, message, sound and disposal")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe",type=Path)
    check(parser.parse_args().exe)
