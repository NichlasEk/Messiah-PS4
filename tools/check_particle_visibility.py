"""Compare sphere clipping with original43ef60 and420200 (no hooks/substitutions)."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);scene=base;model=base+4096;clip=base+8192;camera=base+12288;point=base+16384;stack=base+32768;stop=base+49152
    u.mem_write(scene+0x1c,struct.pack('<I',model));u.mem_write(model+0x70,struct.pack('<I',clip))
    fn=c.CDLL(str(library.resolve())).messiah_particle_visibility
    fn.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.POINTER(c.c_int8)]
    rng=random.Random(43);counts=[0,0];modes=[0,0,0]
    for case in range(8192):
        mode=case%3;radius=rng.choice([-2.0,0.0,2.0,100.0,float('nan'),float('inf')]) if case%4==0 else rng.uniform(0,1000)
        position=[rng.uniform(-1000,1000) for _ in range(3)]
        planes=[rng.uniform(-10,10) for _ in range(20)];other=[rng.uniform(-10,10) for _ in range(16)]
        if case%2==0:
            position=[0,0,0];planes=[0,0,0,1]*5;other=[0,0,0,1]*4
            index=(case//2)%5;planes[index*4+3]=-radius
            if index<4:other[index*4+3]=-radius
        if case%17==0:planes[3]=float('nan');other[3]=float('nan')
        p=struct.pack('<3f',*position);cp=struct.pack('<20f',*planes);sp=struct.pack('<16f',*other)
        u.mem_write(point,p);u.mem_write(camera+0xe0,cp);u.mem_write(clip+0x4c,sp)
        u.mem_write(0x71531c,struct.pack('<I',scene if mode==1 else 0))
        u.mem_write(stack,struct.pack('<3IfI',stop,0 if mode==0 else scene,point,radius,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43ef60,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=u.reg_read(UC_X86_REG_EAX);assert expected in (0,1)
        pb=c.create_string_buffer(p);cb=c.create_string_buffer(cp);sb=c.create_string_buffer(sp);visible=c.c_int8(-7)
        assert not fn(pb,radius,cb,sb if mode==2 else None,c.byref(visible))
        assert visible.value==expected,(case,mode,visible.value,expected)
        counts[expected]+=1;modes[mode]+=1
    return dict(result='PASS',cases=8192,rejected=counts[0],visible=counts[1],null_current_secondary_cases=modes,scope='Original43ef60 with real420200; supplied camera/scene planes, cached secondary clip object. Equality, negative radii, NaN/infinity and fifth-plane divergence covered. No lazy47e040 plane construction or actual camera/world state proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
