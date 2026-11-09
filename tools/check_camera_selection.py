"""Compare original type60 name search/cache selection; allocator free stub only."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_3dx_triggers import Sequence

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536)
    actor=base;scene=base+4096;model=base+8192;records=base+12288;op=base+16384;name=base+20480;frame=base+32768;stack=base+49152;free=base+60000
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    for at,ptr in [(frame+8,actor),(frame-0x3a8,op),(actor+0x234,scene),(scene+0x1c,model),(model+0x6c,records),(op+12,name),(0x4fda6c,free),(0x7ff3c0,0)]:put(at,'I',ptr)
    u.mem_write(free,b'\xc3')
    assert struct.unpack_from('<I',im,0x80aedc+60*4-pe.OPTIONAL_HEADER.ImageBase)[0]==0x45d850
    fn=c.CDLL(str(library.resolve())).messiah_camera_sequence_select
    fn.argtypes=[c.POINTER(Sequence),c.c_size_t,c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(c.c_size_t),c.POINTER(c.c_uint8)]
    rng=random.Random(60)
    for case in range(4096):
        count=rng.randrange(1,17);seqs=(Sequence*count)();names=[]
        for i in range(count):
            n=bytes(rng.choice(b'abcXYZ012_-\xc0\xe0') for _ in range(rng.randrange(16)))
            if i and case%4==0:n=names[0]
            names.append(n);seqs[i].name[:]=n+b'\0'*(16-len(n));u.mem_write(records+i*80,n+b'\0'*(80-len(n)))
        query=rng.choice(names).swapcase() if case%3 else b'not_present'
        flags=[0,8,0x80,0x88][case%4];index=rng.randrange(count)
        put(model+28,'H',count);put(op,'BB',60,flags);put(op+4,'I',index);u.mem_write(name,query+b'\0')
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x45d850,0x45d942,count=20000);assert u.reg_read(UC_X86_REG_EIP)==0x45d942
        selected=c.c_size_t(index);matched=c.c_uint8(77)
        assert fn(seqs,count,query+b'\0' if flags else None,len(query)+1,count,c.byref(selected),c.byref(matched))==0
        assert selected.value==struct.unpack('<I',u.mem_read(op+4,4))[0],case
        assert matched.value==(bool(flags) and u.mem_read(op+1,1)[0]==0),case
    return dict(result='PASS',cases=4096,scope='Original45d850..45d942 with real4e6f10 default-C-locale comparison and free stub; first match, duplicate/case/high-byte names, missing names retain ordinal and cached-index path. Excludes mode transition and activation.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
