"""Compare position override precedence against the local original executable."""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    u.mem_map(base, 65536)
    # Only diagnostic printf is replaced; all selection branches run unchanged.
    def printf(uc, address, size, context):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ret, = struct.unpack('<I', uc.mem_read(sp, 4))
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, ret)
    u.hook_add(UC_HOOK_CODE, printf, begin=0x4248f0, end=0x4248f0)
    f = c.CDLL(str(library.resolve())).messiah_camera_position_override
    f.argtypes = [c.c_void_p, c.c_uint8, c.c_uint8, c.c_void_p, c.c_uint8, c.c_void_p]
    f.restype = c.c_int
    rng = random.Random(0x4bec3d)
    for case in range(4096):
        diagnostic, first, second = [(case >> bit)&1 for bit in range(3)]
        vectors = [struct.pack('<3f', *(rng.uniform(-100000,100000) for _ in range(3))) for _ in range(3)]
        camera = bytearray(rng.randbytes(512))
        camera[0x4c:0x58] = vectors[0]
        u.mem_write(base, bytes(camera))
        for address, data in [(0x715350,bytes([diagnostic])), (0x4fdb50,b'\0'*4),
                              (0x7fdda4,bytes([first])), (0x7fdda8,bytes([second])),
                              (0x7fddd8,vectors[1]), (0x7fddcc,vectors[2])]:
            u.mem_write(address,data)
        u.reg_write(UC_X86_REG_ESP, base+32768)
        u.reg_write(UC_X86_REG_EBP, base)
        u.emu_start(0x4bebcf,0x4bec7f,count=1000)
        native = c.create_string_buffer(vectors[0],12)
        a,b = c.create_string_buffer(vectors[1]),c.create_string_buffer(vectors[2])
        assert f(native,diagnostic,first,a,second,b)==0
        camera[0x4c:0x58] = native.raw
        assert bytes(camera)==bytes(u.mem_read(base,512)), case
    # Finite boundary is a native validation policy, not original behavior.
    native = c.create_string_buffer(vectors[0],12)
    invalid = (c.c_float*3)(float('nan'),0,0)
    assert f(native,0,1,invalid,0,None)==-1 and native.raw==vectors[0]
    assert f(native,0,1,invalid,1,b)==0 and native.raw==vectors[2]
    assert f(native,1,1,None,1,None)==0
    return {'cases':4096,'whole_camera_bytes':512,'hook':'diagnostic printf only','status':'pass'}


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('exe',type=Path)
    parser.add_argument('library',type=Path)
    args = parser.parse_args()
    print(json.dumps(check(args.exe,args.library),sort_keys=True))
