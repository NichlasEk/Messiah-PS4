"""Compare negative locked camera source without terrain alignment (4c045c)."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EBX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);camera=base;actor=base+4096;stack=base+32768
    def diagnostic(uc,address,size,context):
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,diagnostic,begin=0x4248f0,end=0x4248f0)
    fn=c.CDLL(str(library.resolve())).messiah_camera_locked_source
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_float,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4c045c)
    for case in range(4096):
        position=struct.pack('<3f',*(rng.uniform(-10000,10000) for _ in range(3)))
        euler=struct.pack('<3f',*(rng.uniform(-8192,8192) for _ in range(3))) if case%16 else bytes(12)
        yaw=struct.unpack('<f',struct.pack('<f',rng.uniform(-100,100)))[0]
        before=bytearray(rng.randbytes(512));before[0x94:0xa0]=euler
        u.mem_write(camera,bytes(before));u.mem_write(actor+0x18,position);u.mem_write(0x717c70,struct.pack('<f',yaw))
        for reg,val in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,camera),(UC_X86_REG_EBX,actor)]:u.reg_write(reg,val)
        u.emu_start(0x4c045c,0x4c063d,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4c063d
        after=bytes(u.mem_read(camera,512));out=c.create_string_buffer(40);angle=c.c_float()
        assert not fn(position,euler,yaw,out,c.byref(angle))
        expected=b''.join(after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)])
        assert out.raw==expected,(case,struct.unpack('<10f',out.raw),struct.unpack('<10f',expected))
        assert bytes(angle)==after[0x1b0:0x1b4]
        for a,n,payload in [(0x34,12,out.raw[:12]),(0x4c,12,out.raw[12:24]),(0x70,12,out.raw[24:36]),(0x1c4,4,out.raw[36:]),(0x1b0,4,bytes(angle))]:before[a:a+n]=payload
        assert bytes(before)==after,case
    return dict(result='PASS',cases=4096,scope='Original4c045c..4c063d real rotation/normalization helpers; only diagnostic4248f0 replaced. Whole512 camera bytes checked, including untouched fields. Excludes player alignment and header160 bit400000 terrain branch.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
