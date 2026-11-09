"""Compare post-selection camera activation against original45d97a."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_camera_timeline import Motion,Timeline

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);actor=base;scene=base+4096;model=base+8192;record=base+12288;op=base+16384;frame=base+32768;stack=base+49152
    for addr,val in [(frame+8,actor),(frame-0x3a8,op),(actor+0x234,scene),(scene+0x1c,model),(model+0x6c,record),(op+4,0),(0x715398,actor)]:u.mem_write(addr,struct.pack('<I',val))
    fn=c.CDLL(str(library.resolve())).messiah_camera_timeline_begin
    fn.argtypes=[c.c_void_p,c.c_void_p,c.POINTER(Motion),c.POINTER(Timeline)]
    rng=random.Random(0x45d97a)
    for case in range(4096):
        bounds=struct.pack('<4f',*(rng.uniform(-10000,10000) for _ in range(4)))
        if case%16==0:bounds=struct.pack('<4f',-0.0,0.0,0.0,-0.0)
        main=Motion.from_buffer_copy(struct.pack('<6f',*(rng.uniform(-10000,10000) for _ in range(6))))
        state=Timeline.from_buffer_copy(bytes([0xa5])*c.sizeof(Timeline))
        u.mem_write(record+0x18,bounds[:8]);u.mem_write(record+0x38,bounds[8:])
        u.mem_write(0x4fd7ec,bytes(main)[:12]);u.mem_write(0x4fd810,bytes(main)[12:])
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x45d97a,0x45da5f,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x45da5f
        assert fn(c.create_string_buffer(bounds[:8]),c.create_string_buffer(bounds[8:]),c.byref(main),c.byref(state))==0
        expected=bytes(u.mem_read(0x7fdd4c,8))+bytes(u.mem_read(0x7fdd58,4))+bytes(u.mem_read(0x7fdd48,4))+bytes(u.mem_read(0x7fdd5c,4))+struct.pack('<I',u.mem_read(0x7fddb0,1)[0])+bytes(u.mem_read(0x7fdd60,24))
        assert bytes(state)==expected,case
        assert struct.unpack('<I',u.mem_read(0x7fdd7c,4))[0]==record
        assert struct.unpack('<I',u.mem_read(0x7fdd78,4))[0]==scene
    original=bytes(state);bad=c.create_string_buffer(struct.pack('<2f',float('nan'),0))
    assert fn(bad,c.create_string_buffer(bounds[8:]),c.byref(main),c.byref(state))==-1 and bytes(state)==original
    return dict(result='PASS',cases=4096,scope='Original45d97a..45da5f without hooks. All48 timeline bytes exact; explicit main camera snapshot, both range orderings and signed zero. Excludes scene/name resolution, mode transition and track ownership.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
