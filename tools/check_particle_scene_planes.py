"""Compare complete original47e040 plane construction using a supplied clip object."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);scene=base;model=base+4096;clip=base+8192;camera=base+12288;stack=base+32768;stop=base+49152
    u.mem_write(scene+0x1c,struct.pack('<I',model));u.mem_write(model+0x70,struct.pack('<I',clip))
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_particle_scene_planes
    fn.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.c_void_p];fn.restype=c.c_int
    visibility=lib.messiah_particle_visibility
    visibility.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.POINTER(c.c_int8)]
    rng=random.Random(470040);visible_counts=[0,0]
    for case in range(4096):
        bounds=[rng.randrange(-32768,32768) for _ in range(4)]
        projection=rng.uniform(0.01,4096)
        rotation=[rng.uniform(-1,1) for _ in range(9)];origin=[rng.uniform(-10000,10000) for _ in range(3)]
        if case%8==0:rotation=[1,0,0,0,1,0,0,0,1]
        if case%16==0:bounds=[0]*4
        if case%32==0:projection=-projection
        bb=struct.pack('<4h',*bounds);rr=struct.pack('<9f',*rotation);oo=struct.pack('<3f',*origin)
        u.mem_write(model+0x34,bb);u.mem_write(camera+0xa8,struct.pack('<f',projection));u.mem_write(camera+0xb0,rr);u.mem_write(camera+0x40,oo)
        before=bytes([0xa5])*0x98;u.mem_write(clip,before)
        u.mem_write(stack,struct.pack('<III',stop,camera,scene));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x47e040,stop,count=3000);assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=bytes(u.mem_read(clip+0x4c,64));out=c.create_string_buffer(64)
        assert fn(c.create_string_buffer(bb),projection,c.create_string_buffer(rr),c.create_string_buffer(oo),out)==0
        assert out.raw==expected,(case,struct.unpack('<16f',out.raw),struct.unpack('<16f',expected))
        assert bytes(u.mem_read(clip,0x4c))==before[:0x4c]
        assert bytes(u.mem_read(clip+0x8c,12))==before[0x8c:]
        # Exercise consumer43ef60 with the newly generated world planes.
        position=origin if case%2==0 else [rng.uniform(-10000,10000) for _ in range(3)]
        pp=struct.pack('<3f',*position);point=base+16384;radius=10.0
        u.mem_write(point,pp);u.mem_write(0x71531c,struct.pack('<I',0))
        u.mem_write(stack,struct.pack('<3IfI',stop,scene,point,radius,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43ef60,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        visible=c.c_int8(-7)
        assert visibility(c.create_string_buffer(pp),radius,c.create_string_buffer(80),out,c.byref(visible))==0
        assert visible.value==u.reg_read(UC_X86_REG_EAX)
        visible_counts[visible.value]+=1
    sentinel=c.create_string_buffer(bytes([0x5a])*64,64)
    assert fn(None,1,None,None,sentinel)==-1 and sentinel.raw==bytes([0x5a])*64
    return dict(result='PASS',cases=4096,visibility_counts=visible_counts,scope='Complete original47e040 and its math helpers, no hooks; supplied cached clip object, signed bounds, finite nonzero projection, arbitrary finite rotation/origin. All64 output bytes exact; surrounding clip data preserved. Generated planes consumed by original43ef60 and native visibility agree. No allocation or live camera/world proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
