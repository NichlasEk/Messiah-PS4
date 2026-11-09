"""Compare palette conversion with complete original404d30; allocator only stubbed."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);src=base+4096;dest=base+8192;stack=base+32768;stop=stack+4096;alloc=stop+16
    u.mem_write(0x4fda64,struct.pack('<I',alloc));calls=0
    def hook(uc,address,size,unused):
        nonlocal calls
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<II',uc.mem_read(sp,8));assert n==1024
        calls+=1;uc.reg_write(UC_X86_REG_EAX,dest);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=alloc,end=alloc)
    lib=c.CDLL(str(library.resolve()));lib.messiah_dcr_palette_argb.argtypes=[c.c_void_p,c.c_size_t,c.c_uint,c.POINTER(c.c_uint32),c.c_size_t]
    rng=random.Random(0x404d30)
    for case in range(2048):
        depth=24 if case%2 else 16;n=256*(depth//8)
        data=bytes(n) if case<2 else bytes([255])*n if case<4 else rng.randbytes(n)
        u.mem_write(src,data);u.mem_write(base,struct.pack('<HBBI',256,1,depth,src));u.mem_write(dest,b'\xa5'*1024)
        u.mem_write(stack,struct.pack('<III',stop,0,base));u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x404d30,stop,count=100000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        buf=c.create_string_buffer(data);out=(c.c_uint32*256)()
        assert lib.messiah_dcr_palette_argb(buf,n,depth,out,256)==0
        assert bytes(out)==bytes(u.mem_read(dest,1024)),case
        assert bytes(u.mem_read(src,n))==data
        assert bytes(u.mem_read(base,8))==struct.pack('<HBBI',256,1,32,dest)
        assert all(x>>24==255 for x in out)
    assert calls==2048
    return dict(result='PASS',cases=calls,entries=calls*256,scope='Complete404d30 RGB24/RGB555 paths; allocator stub only, exact ARGB and immutable input. All alpha255, including black/index0. No later upload/draw transparency claim.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
