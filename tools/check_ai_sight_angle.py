"""Check complete4478f0, including real normalization/angle helpers, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);other=base+4096;stack=base+32768;stop=base+60000
    fn=c.CDLL(str(library.resolve())).messiah_ai_sight_angle
    fn.argtypes=[c.POINTER(c.c_float)]*3+[c.POINTER(c.c_int32)]
    rng=random.Random(0x4478f0);zero=0;signs=[0,0,0]
    for case in range(8192):
        scale=rng.choice([1e-30,1,1e4,1e30]);a=[rng.uniform(-scale,scale) for _ in range(3)];b=[rng.uniform(-scale,scale) for _ in range(3)]
        rot=[rng.uniform(-scale,scale) for _ in range(12)]
        if case%5==0:a=b[:];zero+=1
        if case%7==0:rot[2]=rot[8]=0
        if case%11==0:
            a=[0,0,0];b=[rng.choice([-1,0,1]),0,rng.choice([-1,0,1])];rot[2]=rng.choice([-1,0,1]);rot[8]=rng.choice([-1,0,1])
        a=(c.c_float*3)(*a);b=(c.c_float*3)(*b);rot=(c.c_float*12)(*rot)
        u.mem_write(base+0x18,bytes(a));u.mem_write(other+0x18,bytes(b));u.mem_write(base+0x78,bytes(rot))
        u.mem_write(stack,struct.pack('<IIII',stop,base,other,rng.getrandbits(32)));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4478f0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=c.c_int32(u.reg_read(UC_X86_REG_EAX)).value;out=c.c_int32(12345)
        assert fn(a,b,rot,c.byref(out))==0
        assert out.value==expected,(case,list(a),list(b),list(rot),out.value,expected)
        signs[(out.value>0)-(out.value<0)+1]+=1
    a=(c.c_float*3)(3.4028234663852886e38,0,0);b=(c.c_float*3)(-3.4028234663852886e38,0,0);out=c.c_int32(12345)
    assert fn(a,b,rot,c.byref(out))==-1 and out.value==12345
    a[0]=float('nan');assert fn(a,b,rot,c.byref(out))==-1 and out.value==12345
    return dict(result='PASS',cases=8192,coincident_cases=zero,negative_zero_positive=signs,scope='Entire4478f0 with real420090/44df80 and no hooks; random bone argument unused. Invalid/overflow native outputs remain unchanged.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
