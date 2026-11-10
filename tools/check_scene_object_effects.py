"""Execute selected-object branch, including cross helpers and actor writes."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBX,UC_X86_REG_EBP,UC_X86_REG_EDI,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536)
    obj,actor,linked,output,args,orient,stack=[base+i for i in (0,1024,2048,3072,4096,5120,32768)]
    assert struct.unpack('<3f',u.mem_read(0x8131e0,12))==(0,1,0)
    fn=c.CDLL(str(library.resolve())).messiah_scn_object_frame
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_void_p];fn.restype=c.c_int
    rng=random.Random(0x4b72e3);max_error=0
    def word(addr):return struct.unpack('<I',u.mem_read(addr,4))[0]
    def put(addr,value):u.mem_write(addr,struct.pack('<I',value))
    for case in range(4096):
        p=struct.pack('<3f',*[rng.uniform(-10000,10000) for _ in range(3)])
        ref=struct.pack('<3f',*[rng.uniform(-10000,10000) for _ in range(3)])
        if case%17==0:p=struct.pack('<3f',0,10,0);ref=bytes(12)
        frame=struct.pack('<12f',*[rng.uniform(-10,10) for _ in range(12)])
        flags=rng.randrange(65536);af=rng.getrandbits(32);lf=rng.getrandbits(32)
        same=case%2;has_link=case%3!=0;has_output=case%5!=0
        u.mem_write(actor,bytes(768));u.mem_write(linked,bytes(768));u.mem_write(stack,bytes(512))
        u.mem_write(obj+16,p);u.mem_write(stack+0x28,ref);put(stack+0x128,obj)
        u.mem_write(0x7fd960,frame);u.mem_write(orient,bytes([0x5a])*48)
        put(args+12,orient if has_output else 0);put(actor+0x268,linked if has_link else 0)
        put(actor+0x240,obj if same else obj+128);put(actor+0x23c,123)
        put(linked+0x23c,456);put(linked+0x138,789)
        u.mem_write(actor+0x186,struct.pack('<H',flags));put(actor+0x188,af);put(linked+0x188,lf)
        for reg,value in ((UC_X86_REG_ESP,stack),(UC_X86_REG_EBX,args),(UC_X86_REG_EBP,actor),(UC_X86_REG_EDI,output)):u.reg_write(reg,value)
        u.emu_start(0x4b72e3,0x4b6d9d,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4b6d9d
        native=c.create_string_buffer(frame);assert fn(c.create_string_buffer(p),c.create_string_buffer(ref),native)==0
        expected=bytes(u.mem_read(0x7fd960,48));values=struct.unpack('<12f',expected)
        actual=struct.unpack('<12f',native.raw[:48]);error=max(abs(a-b) for a,b in zip(actual,values));max_error=max(error,max_error)
        assert error<=1e-6,(case,actual,values)
        assert expected[36:]==frame[36:]
        assert bytes(u.mem_read(output,16))==p+struct.pack('<f',150)
        assert word(actor+0x240)==obj and word(actor+0x23c)==0 and word(actor+0x188)==af&~8
        expected_flags=((flags&~0x200) if same else (flags|0x200))|0x480
        assert struct.unpack('<H',u.mem_read(actor+0x186,2))[0]==expected_flags
        assert word(linked+0x23c)==(0 if has_link else 456)
        assert word(linked+0x138)==(0 if has_link else 789)
        assert word(linked+0x188)==(lf&~8 if has_link else lf)
        assert bytes(u.mem_read(orient,48))==(expected if has_output else bytes([0x5a])*48)
    return dict(cases=4096,status='pass',max_frame_error=max_error,scope='Complete original selected branch and cross helpers, no hooks. Frame compared to native; actor writes checked against explicit expected transitions also covered by native integration tests. Excludes other target/no-target branches and scheduler.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),sort_keys=True))
