"""Compare native particle table span to original CMP loader4b2e9d..4b2ef1."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from check_cmp_lights import Span

def check(cmp,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EDI
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768
    data=cmp.read_bytes();header=struct.unpack_from('<11I',data);cursor=44;reads=[]
    def hook(uc,address,size,unused):
        nonlocal cursor
        if address!=0x424b50:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,handle,dest,length=struct.unpack('<4I',uc.mem_read(sp,16))
        assert handle==123 and cursor+length<=len(data)
        reads.append((cursor,dest,length));uc.mem_write(dest,data[cursor:cursor+length]);cursor+=length
        uc.reg_write(UC_X86_REG_EAX,dest);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook);u.mem_write(base,data[:44]);u.reg_write(UC_X86_REG_EAX,base)
    u.reg_write(UC_X86_REG_EDI,123);u.reg_write(UC_X86_REG_ESP,stack)
    u.emu_start(0x4b2e9d,0x4b2ef1,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x4b2ef1
    assert len(reads)==2 and reads[1][1]==0x5c1e30
    fn=c.CDLL(str(library.resolve())).messiah_cmp_particles
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Span),c.POINTER(c.c_size_t)]
    source=c.create_string_buffer(data);span=Span();count=c.c_size_t()
    assert not fn(source,len(data),c.byref(span),c.byref(count))
    assert span.offset==reads[1][0] and span.length==reads[1][2]==count.value*516
    assert count.value==header[1]==struct.unpack('<I',u.mem_read(0x5cdfb0,4))[0]
    assert bytes(u.mem_read(0x5c1e30,span.length))==data[span.offset:span.offset+span.length]
    before=bytes(span);old=count.value
    for length in [0,43,span.offset,span.offset+span.length-1,len(data)-1]:
        assert fn(source,length,c.byref(span),c.byref(count))==-1
        assert bytes(span)==before and count.value==old
    return dict(result='PASS',templates=count.value,bytes=span.length,offset=span.offset,scope='Original4b2e9d..4b2ef1 with file-read hook only; all original516-byte particle templates match native span. Full-CMP truncation rejects atomically. No instance creation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
