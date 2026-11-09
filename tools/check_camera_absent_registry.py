"""Show original absent-registry camera behavior depends on prior stack bytes.

This diagnoses an original undefined-input path; it is not native equivalence.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def check(exe):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+32768;u.mem_map(base,65536)
    desired=struct.pack('<3f',100,200,300);target=struct.pack('<3f',4,5,6)
    results=[]
    for scratch in ((1,2,3),(-7,11,19)):
        camera=bytearray(512);camera[0x4c:0x58]=desired;camera[0x70:0x7c]=target
        u.mem_write(base,bytes(camera));u.mem_write(stack,bytes(512))
        seed=struct.pack('<3f',*scratch);u.mem_write(stack+0x38,seed)
        u.mem_write(0x715324,b'\0'*4);u.mem_write(0x4f89d8,b'\0')
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,base)
        u.emu_start(0x4bec7f,0x4befa6,count=2000)
        assert u.reg_read(UC_X86_REG_EIP)==0x4befa6
        actual=bytes(u.mem_read(base,512))
        assert actual[0x40:0x4c]==seed and actual[0x40:0x4c]!=desired
        assert actual[0x64:0x70]==target and actual[0x4c:0x58]==desired
        results.append(list(struct.unpack('<3f',actual[0x40:0x4c])))
    assert results[0]!=results[1]
    return {'cases':2,'hooks':0,'result':'confirmed prior-stack dependence',
            'scope':'Original absent scene registry, snap branch; no native equivalence claim.'}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('exe',type=Path)
    args=parser.parse_args()
    print(json.dumps(check(args.exe),sort_keys=True))
