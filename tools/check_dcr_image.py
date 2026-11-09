"""Compare actor numbered-image decoder with original465af0 and its helpers."""
import argparse,ctypes as c,hashlib,json,struct,random
from pathlib import Path
class Image(c.Structure):
    _fields_=[('data',c.c_void_p),('size',c.c_size_t),('pixel_offset',c.c_size_t),('pixel_bytes',c.c_size_t),('width',c.c_uint16),('height',c.c_uint16),('depth',c.c_uint8)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);mapped=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(mapped)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,mapped)
    base=0x10000000;u.mem_map(base,0x2000000);desc=base+0x1000000;stack=desc+0x10000;stop=stack+4096;alloc=stop+16;heap_start=stop+4096;heap=heap_start
    u.mem_write(0x5d31c0,struct.pack('<I',alloc))
    def word(at):return struct.unpack('<I',u.mem_read(at,4))[0]
    def allocate(uc,address,size,unused):
        nonlocal heap
        sp=uc.reg_read(UC_X86_REG_ESP);length=word(sp+4);result=heap;heap+=(length+15)&~15;assert heap<base+0x2000000
        uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,word(sp))
    u.hook_add(UC_HOOK_CODE,allocate,begin=alloc,end=alloc)
    lib=c.CDLL(str(library.resolve()));lib.messiah_dcr_image_open.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Image)];lib.messiah_dcr_image_decode.argtypes=[c.POINTER(Image),c.c_void_p,c.c_size_t,c.POINTER(c.c_uint16),c.c_size_t]
    files=sorted(p for p in root.rglob('*') if p.suffix[1:].isdigit() and p.suffix!='.000');assert files
    rng=random.Random(465950);synthetic=[]
    for depth in (8,24):
        for w,h in ((1,1),(1,5),(5,1),(3,7),(4,6),(255,3)):
            data=bytearray(18);struct.pack_into('<HHB',data,12,w,h,depth)
            data+=rng.randbytes((768 if depth==8 else 0)+w*h*(depth//8))
            synthetic.append((f'synthetic-{depth}-{w}-{h}',bytes(data)))
    cases=pixels=palettes=0
    def inputs():
        for path in files:yield str(path),path.read_bytes()
        yield from synthetic
    for label,data in inputs():
        assert len(data)<desc-base
        buf=c.create_string_buffer(data);view=Image();assert not lib.messiah_dcr_image_open(buf,len(data),c.byref(view)),label
        output=c.create_string_buffer(view.pixel_bytes);palette=(c.c_uint16*256)()
        assert not lib.messiah_dcr_image_decode(c.byref(view),output,len(output),palette,len(palette)),label
        heap=heap_start;u.mem_write(base,data);u.mem_write(desc,b'\0'*24);u.mem_write(stack,struct.pack('<3I',stop,base,desc));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x465af0,stop,count=10000000);assert u.reg_read(UC_X86_REG_EIP)==stop,label
        assert bytes(u.mem_read(desc,6))==struct.pack('<3H',view.width,view.height,view.depth),label
        assert bytes(u.mem_read(word(desc+12),view.pixel_bytes))==output.raw,label
        if view.depth==8:
            assert bytes(u.mem_read(word(desc+8),512))==bytes(palette),label
            palettes+=1
        assert buf.raw[:len(data)]==data
        cases+=1;pixels+=view.width*view.height
    return dict(result='PASS',files=len(files),synthetic=len(synthetic),cases=cases,pixels=pixels,palettes=palettes,scope='Full original465af0 plus465880/465950; allocation service only replaced. Metadata, all decoded pixel bytes, and indexed RGB555 palette match. All real corpus images24-bit;8-bit coverage synthetic. No atlas packing, GPU upload or actor rendering.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('root','exe','library'):p.add_argument(name,type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
