"""Check nonnegative no-fixed-source camera math against original block."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EBX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);camera=base;actor=base+4096;other=base+8192;stack=base+32768
    fn=c.CDLL(str(library.resolve())).messiah_camera_detached_source
    fn.argtypes=[c.c_void_p,c.c_float,c.c_float,c.c_void_p,c.c_float,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4bfe5b)
    u.mem_write(0x4f89d0,bytes(4));u.mem_write(0x4f89c0,struct.pack('<f',45))
    u.mem_write(camera+0x10,struct.pack('<2i',640,480));u.mem_write(camera+0xb0,struct.pack('<12f',1,0,0,0,1,0,0,0,1,0,0,0))
    for case in range(4096):
        reference=struct.pack('<3f',*(rng.uniform(-10000,10000) for _ in range(3)))
        euler=struct.pack('<3f',*(rng.uniform(-8192,8192) for _ in range(3)))
        if case%16==0:euler=bytes(12)
        ay,by,yaw=struct.unpack('<3f',struct.pack('<3f',rng.uniform(-1000,1000),rng.uniform(-1000,1000),rng.uniform(-100,100)))
        if case%2:by=ay
        u.mem_write(actor+0x48,reference);u.mem_write(actor+0x1c,struct.pack('<f',ay))
        u.mem_write(other+0x1c,struct.pack('<f',by));u.mem_write(other+0x18d,bytes([0x81]));u.mem_write(other+0x230,bytes(4))
        u.mem_write(actor+0x230,struct.pack('<I',other if case%2==0 else 0))
        u.mem_write(camera+0x94,euler);u.mem_write(0x717c70,struct.pack('<f',yaw))
        for reg,val in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,camera),(UC_X86_REG_EBX,actor)]:u.reg_write(reg,val)
        u.emu_start(0x4bfe5b,0x4c004f,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4c004f
        after=bytes(u.mem_read(camera,512));expected=b''.join(after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)])
        out=c.create_string_buffer(40);angle=c.c_float()
        assert fn(c.create_string_buffer(reference),ay,by,c.create_string_buffer(euler),yaw,out,c.byref(angle))==0
        assert out.raw==expected,(case,struct.unpack('<10f',out.raw),struct.unpack('<10f',expected))
        assert bytes(angle)==after[0x1b0:0x1b4]
    return dict(result='PASS',cases=4096,scope='Original4bfe5b..4c004f including real math and projection helpers, no hooks. All40 target bytes and desired angle exact. Empty/one type81 attached actor. Native comparison covers target math, not projection or list traversal.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
