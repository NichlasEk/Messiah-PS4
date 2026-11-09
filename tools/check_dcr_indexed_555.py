"""Compare indexed atlas transfer against full original425f60, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x20000);desc=base;params=base+256;paldesc=base+512;palette=base+1024;indices=base+4096;dest=base+8192;stack=base+0x18000;stop=stack+4096
    def put(at,fmt,*v):u.mem_write(at,struct.pack('<'+fmt,*v))
    put(0x4fda7c,'B',0);put(paldesc,'HBBI',256,1,32,palette)
    lib=c.CDLL(str(library.resolve()));lib.messiah_dcr_argb_rgb555.argtypes=[c.c_uint32];lib.messiah_dcr_argb_rgb555.restype=c.c_uint16
    rng=random.Random(0x4268f0);total=0
    for case in range(2048):
        w=rng.randrange(1,33);h=rng.randrange(1,33);x=rng.randrange(8);y=rng.randrange(8);pitch=w+x+rng.randrange(8);height=y+h+2
        colors=[rng.getrandbits(32) for _ in range(256)];colors[:5]=[0xff000000,0xff070707,0xff080000,0xff000800,0xff000008]
        data=bytes(rng.randrange(256) for _ in range(w*h));u.mem_write(palette,struct.pack('<256I',*colors));u.mem_write(indices,data)
        put(desc,'HHHHII',pitch,height,16,0,0,dest);put(params+0x14,'HHH',w,h,8);put(params+0x24,'HHII',x,y,paldesc,indices)
        expected=bytearray(b'\xa5'*(pitch*height*2));u.mem_write(dest,bytes(expected))
        put(stack,'III',stop,desc,params);u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x425f60,stop,count=100000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        for row in range(h):
            for col in range(w):struct.pack_into('<H',expected,((y+row)*pitch+x+col)*2,lib.messiah_dcr_argb_rgb555(colors[data[row*w+col]]))
        assert bytes(u.mem_read(dest,len(expected)))==expected,case
        assert bytes(u.mem_read(indices,len(data)))==data
        assert bytes(u.mem_read(palette,1024))==struct.pack('<256I',*colors)
        total+=w*h
    return dict(result='PASS',cases=2048,pixels=total,scope='Complete425f60 indexed8 source, ARGB32 palette, RGB555 atlas, no hooks. Random rectangles/atlas stride, unchanged borders/source/palette, mipmap disabled. No GPU filtering claim.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
