"""Compare original full425f60 RGB555 palette conversion with native PIK RGB."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path

def check(palette,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);src=base;dst=base+256;pal=base+512;colors=base+1024;indices=base+2048;output=base+4096;stack=base+32768;stop=base+60000
    a=bytearray(48);struct.pack_into('<HHH',a,0x14,256,1,8);struct.pack_into('<II',a,0x28,pal,indices);u.mem_write(src,bytes(a))
    b=bytearray(16);struct.pack_into('<HHH',b,0,256,1,24);struct.pack_into('<I',b,12,output);u.mem_write(dst,bytes(b))
    u.mem_write(pal,struct.pack('<HBBI',256,1,16,colors));u.mem_write(indices,bytes(range(256)))
    fn=c.CDLL(str(library.resolve())).messiah_pik_palette_rgb
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t]
    original=palette.read_bytes();assert len(original)==512
    palettes=[struct.pack('<256H',*range(i,i+256)) for i in range(0,65536,256)]+[original]
    ib=c.create_string_buffer(bytes(range(256)))
    for table in palettes:
        u.mem_write(colors,table);u.mem_write(output,bytes([0xa5])*768)
        u.mem_write(stack,struct.pack('<3I',stop,dst,src));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x425f60,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        pb=c.create_string_buffer(table);out=c.create_string_buffer(768)
        assert not fn(pb,512,ib,256,out,768)
        assert out.raw==bytes(u.mem_read(output,768))
    return dict(result='PASS',colors=65792,scope='Full425f60 without hooks, all65536 RGB555 words including bit15 and all256 supplied Explo.PAL entries. RGB24 only; no particle blend/alpha or GPU proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('palette',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.palette,a.exe,a.library),indent=2))
