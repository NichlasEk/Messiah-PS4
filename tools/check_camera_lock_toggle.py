"""Compare the complete original post-motion camera lock toggle without hooks."""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path


class Lock(c.Structure):
    _fields_ = [('position', c.c_float*3), ('enabled', c.c_uint8)]


def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    u.mem_map(base, 65536)
    f = c.CDLL(str(library.resolve())).messiah_camera_position_lock_toggle
    f.argtypes = [c.POINTER(Lock),c.c_uint8,c.POINTER(c.c_uint8),c.c_void_p]
    f.restype = c.c_int
    rng = random.Random(0x4befa6)
    counts = {'enable':0,'disable':0,'untouched':0}
    for case in range(4096):
        debug, request, enabled = [rng.randrange(1,256) if case&(1<<bit) else 0 for bit in range(3)]
        vectors = [struct.pack('<3f', *(rng.uniform(-100000,100000) for _ in range(3))) for _ in range(2)]
        camera = bytearray(rng.randbytes(512))
        camera[0x40:0x4c] = vectors[0]
        u.mem_write(base, bytes(camera))
        u.mem_write(0x4fdb50,struct.pack('<I',debug))
        u.mem_write(0x4fe1e6,bytes([request]))
        u.mem_write(0x7fdda8,bytes([enabled]))
        u.mem_write(0x7fddcc,vectors[1])
        u.reg_write(UC_X86_REG_ESP,base+32768)
        u.reg_write(UC_X86_REG_EBP,base)
        u.emu_start(0x4befa6,0x4beff0,count=1000)
        lock = Lock.from_buffer_copy(vectors[1]+bytes([enabled])+b'\0'*3)
        key = c.c_uint8(request)
        position = c.create_string_buffer(vectors[0],12)
        assert f(c.byref(lock),debug,c.byref(key),position)==0
        assert bytes(lock.position)==bytes(u.mem_read(0x7fddcc,12)), case
        assert lock.enabled==u.mem_read(0x7fdda8,1)[0], case
        assert key.value==u.mem_read(0x4fe1e6,1)[0], case
        assert bytes(camera)==bytes(u.mem_read(base,512)), case
        counts['disable' if debug and request and enabled else 'enable' if debug and request else 'untouched']+=1
    # Native validation policy: only an enabling capture needs finite current.
    lock=Lock();key=c.c_uint8(1);invalid=(c.c_float*3)(float('nan'),0,0)
    before=bytes(lock)
    assert f(c.byref(lock),1,c.byref(key),invalid)==-1
    assert bytes(lock)==before and key.value==1
    lock.enabled=255
    assert f(c.byref(lock),1,c.byref(key),None)==0 and not key.value and not lock.enabled
    return {'cases':4096,'hooks':0,'status':'pass',**counts}


if __name__ == '__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('exe',type=Path)
    parser.add_argument('library',type=Path)
    args=parser.parse_args()
    print(json.dumps(check(args.exe,args.library),sort_keys=True))
