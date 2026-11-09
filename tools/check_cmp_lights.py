"""Verify real CMP light-template spans against original table loader4b32e0."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
class Span(c.Structure):
    _fields_=[('offset',c.c_size_t),('length',c.c_size_t)]
def check(cmp,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);heap=base+4096;stack=base+32768;stop=stack+4096;allocator=stop+16
    u.mem_write(0x4fda64,struct.pack('<I',allocator));u.mem_write(0x7fe938,bytes(4))
    data=cmp.read_bytes();header=struct.unpack_from('<11I',data);cursor=44+header[0]*264+header[1]*516;start=cursor;allocated=0
    def hook(uc,address,size,unused):
        nonlocal cursor,allocated
        if address not in (allocator,0x424b50):return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,a,b=struct.unpack('<3I',uc.mem_read(sp,12))
        if address==allocator:
            assert a==103;uc.reg_write(UC_X86_REG_EAX,heap+allocated*128);allocated+=1
        else:
            length=struct.unpack('<I',uc.mem_read(sp+12,4))[0]
            assert a==123 and length==103 and b==heap+(allocated-1)*128
            uc.mem_write(b,data[cursor:cursor+length]);cursor+=length
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook);u.mem_write(base,data[:44]);u.mem_write(stack,struct.pack('<3I',stop,123,base));u.reg_write(UC_X86_REG_ESP,stack)
    u.emu_start(0x4b32e0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
    fn=c.CDLL(str(library.resolve())).messiah_cmp_lights
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Span),c.POINTER(c.c_size_t)]
    source=c.create_string_buffer(data);span=Span();count=c.c_size_t()
    assert not fn(source,len(data),c.byref(span),c.byref(count))
    assert span.offset==start and span.length==cursor-start and count.value==allocated==header[2]
    assert struct.unpack('<I',u.mem_read(0x7fe938,4))[0]==count.value
    for i in range(count.value):
        ptr=struct.unpack('<I',u.mem_read(0x7fe8b8+4*i,4))[0]
        assert bytes(u.mem_read(ptr,103))==data[span.offset+i*103:span.offset+(i+1)*103]
    before=bytes(span);old=count.value
    for length in [0,43,span.offset,span.offset+span.length-1,len(data)-1]:
        assert fn(source,length,c.byref(span),c.byref(count))==-1
        assert bytes(span)==before and count.value==old
    return dict(result='PASS',templates=count.value,bytes=span.length,offset=span.offset,scope='Completeoriginal4b32e0+4cdcf0; only allocator/file-read hooks. Every real103-byte template equals native borrowed span; malformed whole-CMP bounds atomic.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
