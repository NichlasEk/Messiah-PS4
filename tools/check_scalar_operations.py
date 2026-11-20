"""Compare native scalar writes with original type-17 handlers in isolated x86."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base;local=base+4096;glob=base+8192;opaddr=base+12288;frame=base+49152
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',opaddr))
    # Populate both overlapping trig tables with the original startup loop.
    uc.reg_write(UC_X86_REG_ESP,frame-8192)
    uc.emu_start(0x439cd6,0x439d23,count=60000)
    assert uc.reg_read(UC_X86_REG_EIP)==0x439d23
    class Scope(c.Structure):
        _fields_=[('locals',c.c_void_p),('globals',c.c_void_p),('parameters',c.c_void_p),
                  ('local_count',c.c_size_t),('global_count',c.c_size_t),('parameter_count',c.c_size_t)]
    native=c.CDLL(str(library.resolve()))
    native.messiah_scalar_operation.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope)]
    native.messiah_scalar_operation.restype=c.c_int
    values=[0,0x80000000,1,0x80000001,0x00800000,0x3f800000,0xbf800000,0x7f7fffff,
            0xff7fffff,0x7f800000,0xff800000,0x7fc00000]
    pairs=[(a,b) for a in values for b in values]
    rng=random.Random(17);pairs.extend((rng.getrandbits(32),rng.getrandbits(32)) for _ in range(200))
    count=0;snan_adjustments=0
    for left,right in pairs:
        for code in (8,10,11,12,13,63,64):
            for flags in (0,0x10,2,0x12,0x20,0x30):
                op=bytearray(32);op[0]=17;op[1]=flags
                struct.pack_into('<I',op,4,0x3f800000 if flags&0x22 else right)
                struct.pack_into('<H',op,10,code)
                variables=struct.pack('<HBBIHBBI',0,1,0,left,0,4,0,right)
                local_buffer=c.create_string_buffer(variables);global_buffer=c.create_string_buffer(variables)
                scope=Scope(c.addressof(local_buffer),c.addressof(global_buffer),None,2,2,0)
                uc.mem_write(local,variables);uc.mem_write(glob,variables);uc.mem_write(opaddr,bytes(op))
                uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192)
                uc.emu_start(0x459580,0x45ea56,timeout=100_000,count=4000)
                if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56:raise ValueError('Original operation exceeded bound')
                status=native.messiah_scalar_operation(bytes(op),32,c.byref(scope))
                expected_local=bytearray(uc.mem_read(local,16));expected_global=bytearray(uc.mem_read(glob,16))
                destination=expected_global if flags&0x10 else expected_local
                bits=struct.unpack_from('<I',destination,4)[0]
                # Unicorn can preserve a signaling NaN on FLD/FSTP. Physical x87
                # quiets it (verified separately); normalize only that quiet bit.
                if bits&0x7f800000==0x7f800000 and bits&0x007fffff and not bits&0x00400000:
                    struct.pack_into('<I',destination,4,bits|0x00400000);snan_adjustments+=1
                if status or local_buffer.raw[:16]!=expected_local or global_buffer.raw[:16]!=expected_global:
                    raise ValueError(f'Write mismatch code={code},flags={flags},bits={left:08x},{right:08x},status={status}, native={local_buffer.raw[:16].hex()}, original={bytes(uc.mem_read(local,16)).hex()}')
                count+=1
    return {'comparisons':count,'codes':[8,10,11,12,13,63,64],'unicorn_snan_quiet_adjustments':snan_adjustments,'result':'PASS',
            'scope':'Type-17 scalar writes, immediate/local/global sources; no gameplay proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
