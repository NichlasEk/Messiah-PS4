"""Original ModelAmbient property update versus native C, no rendering claim."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable,library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;model=actor+4096;stack=actor+32768;stop=actor+61440
    uc.mem_map(actor,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f);uc.mem_write(actor+16,struct.pack('<I',model))
    class Model(c.Structure):_fields_=[('ambient',c.c_float*3)]
    native=c.CDLL(str(library.resolve()));native.messiah_model_ambient.argtypes=[c.POINTER(Model),c.c_int32,c.c_int32,c.c_int32]
    states=[(1.,1.,1.),(.3,.3,.3),(.2,1.,1.),(1.,.2,1.),(1.,1.,.2),(8.,4.,2.),(-1.,1.,1.)]
    args=[(255,128,64),(2048,2048,2048),(1,-1,0),(0,0,0),(-4,-7,-7),(-1000,-1001,-999),
          (-2147483648,2147483647,2147483647),(0,2147483647,-2147483648)]
    cases=[(s,a) for s in states for a in args];rng=random.Random(30)
    cases.extend((tuple(rng.uniform(.25,10) for _ in range(3)),tuple(rng.randint(-5000,5000) for _ in range(3))) for _ in range(2000))
    for state,arguments in cases:
        before=bytearray([0xa5]*256);before[0x8c:0x98]=struct.pack('<3f',*state)
        uc.mem_write(model,bytes(before));uc.mem_write(stack,struct.pack('<IIiii',stop,actor,*arguments))
        uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x44e0e0,stop,timeout=100_000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        native_model=Model((c.c_float*3)(*state))
        if native.messiah_model_ambient(c.byref(native_model),*arguments):raise ValueError('Native rejected input')
        expected=bytes(uc.mem_read(model,256));actual=bytearray(before)
        actual[0x8c:0x98]=bytes(native_model)
        if expected!=actual:raise ValueError(f'Mismatch state={state}, args={arguments}')
    return {'comparisons':len(cases),'result':'PASS','scope':'ModelAmbient RGB state update only; renderer not connected.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
