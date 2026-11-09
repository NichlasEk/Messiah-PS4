"""Compare type23 Print operands/text with the original handler."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_scalar_runtime import Scope

class Print(c.Structure):
    _fields_=[('text',c.c_void_p),('length',c.c_size_t),('value',c.c_double),('has_value',c.c_int)]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;frame=base+49152
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    calls=[]
    def sink(uc,address,size,user):
        esp=uc.reg_read(UC_X86_REG_ESP);pointer=struct.unpack('<I',uc.mem_read(esp+4,4))[0]
        text=bytes(uc.mem_read(pointer,64)).split(b'\0')[0]
        calls.append((text,bytes(uc.mem_read(esp+8,8))))
        ret=struct.unpack('<I',uc.mem_read(esp,4))[0];uc.reg_write(UC_X86_REG_ESP,esp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    uc.hook_add(UC_HOOK_CODE,sink,begin=0x4248f0,end=0x4248f0)
    fn=c.CDLL(str(library.resolve())).messiah_script_print_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(Print)]
    rng=random.Random(23)
    for case in range(1000):
        flags=(0x88,0x89,0x98)[case%3];integer=rng.randint(-2147483648,2147483647) if flags==0x88 else 0
        if case%12==0:integer=-1
        number=rng.uniform(-100000,100000);entry=struct.pack('<HBBf',0,1,0,number)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry);scope=Scope(c.addressof(lb),c.addressof(gb),None,1,1,0)
        op=bytearray(32);op[0]=23;op[1]=flags;struct.pack_into('<i',op,4,integer)
        text=b'VALUE: \0';struct.pack_into('<I',op,12,len(text));serialized=bytes(op)+text
        struct.pack_into('<I',op,12,base+256)
        uc.mem_write(base,bytes(op));uc.mem_write(base+256,text);uc.mem_write(local,entry);uc.mem_write(glob,entry)
        uc.mem_write(frame+8,struct.pack('<I',actor));uc.mem_write(frame-0x3a8,struct.pack('<I',base))
        uc.emu_start(base+60000,base+60002,count=1);uc.reg_write(UC_X86_REG_EBP,frame);uc.reg_write(UC_X86_REG_ESP,frame-8192);calls.clear()
        uc.emu_start(0x45fbb0,0x45ea56,timeout=1000000,count=5000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x45ea56 or len(calls)!=2:raise ValueError('Original bound/output')
        out=Print();source=c.create_string_buffer(serialized)
        if fn(source,len(serialized),c.byref(scope),c.byref(out)):raise ValueError('Native decode')
        if c.string_at(out.text,out.length)!=calls[0][0] or out.has_value!=(integer!=-1):raise ValueError('Text/optional number mismatch')
        if out.has_value and struct.pack('<d',out.value)!=calls[1][1]:raise ValueError(f'Value mismatch {case}')
        if calls[1][0]!=(b'%6.2f\n' if out.has_value else b'\n'):raise ValueError('Format mismatch')
    return dict(result='PASS',cases=1000,scope='Original45fbb0 Print operand resolver and sink arguments; only logging sink hooked. No debug actor filter or formatter implementation compared.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
