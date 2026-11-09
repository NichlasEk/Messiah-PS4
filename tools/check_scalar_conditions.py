"""Differential native/x86 check of scalar conditions; original stays local."""
import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW
    raw=executable.read_bytes()
    digest=hashlib.sha256(raw).hexdigest()
    if digest!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    arena=0x10000000;stack=arena+32768;node=arena+4096;stop=arena+61440
    uc.mem_map(arena,65536)
    uc.reg_write(UC_X86_REG_FPCW,0x37f)
    native=ctypes.CDLL(str(library.resolve()))
    native.messiah_scalar_condition.argtypes=[ctypes.c_uint8,ctypes.c_float,
                                              ctypes.c_float,ctypes.POINTER(ctypes.c_int)]
    native.messiah_scalar_condition.restype=ctypes.c_int
    # Signed zero, subnormals, normal extrema, infinities, quiet/signaling NaNs.
    values=[0,0x80000000,1,0x80000001,0x007fffff,0x00800000,0x3f800000,
            0xbf800000,0x7f7fffff,0xff7fffff,0x7f800000,0xff800000,
            0x7fc00000,0x7f800001,0xffc00001]
    pairs=[(a,b) for a in values for b in values]
    rng=random.Random(0x4d4553)
    pairs.extend((rng.getrandbits(32),rng.getrandbits(32)) for _ in range(1000))
    count=0
    for left,right in pairs:
        a=struct.unpack('<f',struct.pack('<I',left))[0]
        b=struct.unpack('<f',struct.pack('<I',right))[0]
        for code in (1,2,3,4,5,6,7,8,9,35):
            record=bytearray(32);record[2]=code
            uc.mem_write(node,bytes(record))
            uc.mem_write(stack,struct.pack('<IIII',stop,node,left,right))
            uc.reg_write(UC_X86_REG_ESP,stack)
            uc.emu_start(0x44d510,stop,timeout=100_000,count=1000)
            if uc.reg_read(UC_X86_REG_EIP)!=stop:
                raise ValueError('Original condition routine did not return within bound')
            expected=ctypes.c_int32(uc.reg_read(UC_X86_REG_EAX)).value
            result=ctypes.c_int(-1)
            status=native.messiah_scalar_condition(code,a,b,ctypes.byref(result))
            if status or expected!=result.value:
                raise ValueError(f'Mismatch code={code} bits={left:08x},{right:08x}: '
                                 f'original={expected}, native={result.value}')
            count+=1
    return {'original_sha256':digest,'codes':[1,2,3,4,5,6,7,8,9,35],
            'input_pairs':len(pairs),'comparisons':count,'result':'PASS',
            'scope':'Scalar predicate results; no script execution or console proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
