"""Compare actor constructor position stage4455db..44564f with native code."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Position(c.Structure):
    _fields_=[('positions',(c.c_float*3)*5),('valid',c.c_uint32)]

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;header=actor+4096;spawn=actor+8192;stack=actor+16384
    u.mem_map(actor,32768)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_position_init
    fn.argtypes=[c.POINTER(Position),c.c_void_p,c.c_size_t,c.POINTER(c.c_float)]
    rng=random.Random(0x4455db);adjusted=0
    for case in range(4096):
        h=bytearray(542);h[8]=rng.randrange(256);struct.pack_into('<Hh',h,32,rng.randrange(65536),rng.randrange(-32768,32768))
        p=(c.c_float*3)(*(rng.uniform(-1e8,1e8) for _ in range(3)))
        if case%4==0:p[1]=rng.choice([0.,-0.,.5,-.5,16777216.,-16777216.,3.4028234663852886e38])
        u.mem_write(header,bytes(h));u.mem_write(spawn,bytes(p));u.mem_write(actor,b'\xa5'*1024);u.mem_write(actor+0x18d,bytes([h[8]]))
        u.mem_write(stack+0xec,struct.pack('<I',spawn));u.mem_write(stack+0xa4,struct.pack('<I',header))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,actor)
        u.emu_start(0x4455db,0x44564f,count=100)
        assert u.reg_read(UC_X86_REG_EIP)==0x44564f
        out=Position();buf=c.create_string_buffer(bytes(h));assert not fn(c.byref(out),buf,len(h),p)
        assert out.valid==1 and bytes(out.positions)==bytes(u.mem_read(actor+0x18,60))
        assert bytes(u.mem_read(actor+0x54,16))==b'\xa5'*16
        adjusted+=bool(h[8]&8)
    return dict(result='PASS',cases=4096,height_adjusted=adjusted,scope='Original constructor position-copy/height-adjust stage only, caller-supplied spawn coordinates; no level placement or collision proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
