"""Compare locked ground camera orchestration; only scene ray service is scripted."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
Ray=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_void_p,c.c_void_p,c.POINTER(c.c_uint32),c.c_void_p)
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);camera=base;player=base+4096;actor=base+8192;stack=base+32768
    u.mem_write(0x715398,struct.pack('<I',player));u.mem_write(player+0x234,struct.pack('<I',123))
    calls=[];native_calls=[];bits=[];normals=[]
    def hook(uc,address,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<12I',uc.mem_read(sp,48))
        ret,out,scene,start,end,prepared,iterations,unused,flagptr,unused2,mode,extra=args
        assert scene==123 and prepared==unused==unused2==0 and iterations==1 and mode&255==extra&255==0
        incoming=struct.unpack('<I',uc.mem_read(flagptr,4))[0];i=len(calls)
        calls.append((bytes(uc.mem_read(start,12)),bytes(uc.mem_read(end,12)),incoming))
        uc.mem_write(flagptr,struct.pack('<I',incoming|bits[i]));uc.mem_write(0x5b1994,normals[i]);uc.mem_write(out,bytes(uc.mem_read(end,12)))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=0x42b0d0,end=0x42b0d0)
    @Ray
    def ray(context,start,end,flags,normal):
        i=len(native_calls);native_calls.append((c.string_at(start,12),c.string_at(end,12),flags[0]))
        flags[0]|=bits[i];c.memmove(normal,normals[i],12);return 0
    fn=c.CDLL(str(library.resolve())).messiah_camera_ground_source
    fn.argtypes=[c.c_void_p,Ray,c.c_void_p,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4c00cf);total=0
    for case in range(4096):
        source=struct.pack('<25f',*(rng.uniform(-10000,10000) for _ in range(13)),*(rng.uniform(-2,2) for _ in range(12)))
        bits[:]=[1 if case%3==0 else 0,4 if case%3==1 else 0]
        normals[:]=[struct.pack('<3f',*(rng.uniform(-2,2) for _ in range(3))) for _ in range(2)]
        if case%16==0:normals[:]=[bytes(12),bytes(12)]
        before=bytearray(rng.randbytes(512));before[0x40:0x4c]=source[:12];u.mem_write(camera,bytes(before))
        for at,data in [(player+0x18,source[12:24]),(player+0x1b0,source[24:28]),(player+0x48,source[28:40]),(actor+0x48,source[40:52]),(player+0x78,source[52:100])]:u.mem_write(at,data)
        calls.clear();native_calls.clear()
        for reg,val in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,camera),(UC_X86_REG_EBX,actor),(UC_X86_REG_EAX,player)]:u.reg_write(reg,val)
        u.emu_start(0x4c00cf,0x4c0451,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4c0451
        out=c.create_string_buffer(40);angle=c.c_float();assert not fn(source,ray,None,out,c.byref(angle))
        assert native_calls==calls,case;total+=len(calls)
        after=bytes(u.mem_read(camera,512));expected=b''.join(after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)])
        assert out.raw==expected,(case,struct.unpack('<10f',out.raw),struct.unpack('<10f',expected))
        assert bytes(angle)==after[0x1b0:0x1b4]
        for a,n,payload in [(0x34,12,out.raw[:12]),(0x4c,12,out.raw[12:24]),(0x70,12,out.raw[24:36]),(0x1c4,4,out.raw[36:]),(0x1b0,4,bytes(angle))]:before[a:a+n]=payload
        assert bytes(before)==after,case
    return dict(result='PASS',cases=4096,rays=total,scope='Original4c00cf..4c0451, only42b0d0 scripted. Exact ray arguments/flags, real cross/transform helpers, whole512 camera bytes. First/second hit and both-miss, nonunit/zero normals. Not real scene collision proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
