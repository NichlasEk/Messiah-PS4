"""Verify complete original46bed0 row advance and skipped-row flag updates."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);instance=base;part=base+256;groups=base+2048;stack=base+8192;stop=stack+1024
    lib=c.CDLL(str(library.resolve()));lib.messiah_topology_next_row.argtypes=[c.c_uint32,c.c_uint32,c.c_uint32,c.c_uint32,c.POINTER(c.c_uint8),c.c_size_t,c.POINTER(c.c_uint32)]
    rng=random.Random(0x46bed0);cases=0
    for n in range(4096):
        count=64;flags=bytes(rng.randrange(256) for _ in range(count));arr=(c.c_uint8*count).from_buffer_copy(flags)
        current=rng.randrange(32<<16);step=rng.randrange(1,32<<16);end=rng.randrange(64<<16);bits=rng.randrange(1024)
        u.mem_write(instance,struct.pack('<I',bits));u.mem_write(instance+0x58,struct.pack('<I',step))
        for i in range(count):u.mem_write(part+36+i*4,struct.pack('<I',groups+i*8));u.mem_write(groups+i*8+1,flags[i:i+1])
        u.mem_write(stack,struct.pack('<5I',stop,instance,part,current,end));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46bed0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=c.c_uint32();assert not lib.messiah_topology_next_row(current,step,end,bits,arr,count,c.byref(out))
        assert out.value==u.reg_read(UC_X86_REG_EAX)
        assert bytes(arr)==bytes(u.mem_read(groups+i*8+1,1)[0] for i in range(count));cases+=1
    return dict(result='PASS',cases=cases,scope='Complete46bed0 no hooks, returned16.16 cursor and all group flags. Positive nonoverflowing cursor/step/end only; no mesh stitching proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
