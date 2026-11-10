"""Compare original object angle/range ranking, including real angle helpers."""
import argparse,ctypes as c,hashlib,json,random,struct,math
from pathlib import Path
class Aim(c.Structure):
    _fields_=[('angle_limit',c.c_double),('distance_squared_limit',c.c_double),('selected',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EIP,UC_X86_REG_FPSW,UC_X86_REG_FP0
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);obj=base;stack=base+32768
    fn=c.CDLL(str(library.resolve())).messiah_scn_object_rank
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_void_p,c.c_int32,c.c_size_t,c.POINTER(Aim)];fn.restype=c.c_int
    # Unicorn's FPATAN result has only a double mantissa. Native keeps actual
    # x87 precision; do not round production math to emulate this oracle limit.
    rounded=0;max_error=0.0
    def observe(uc,address,size,context):
        nonlocal rounded
        top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7
        mantissa,exponent=uc.reg_read(UC_X86_REG_FP0+top)
        rounded+=not(mantissa&2047)
    for address in (0x44dfda,0x44e08c):
        u.hook_add(UC_HOOK_CODE,observe,begin=address,end=address)
    rng=random.Random(0x4b7560);accepted=0
    for case in range(4096):
        mode=-1 if case%2 else 0;slot=case%128
        origin=[rng.uniform(-1000,1000) for _ in range(3)]
        pos=[v+rng.uniform(-300,300) for v in origin]
        facing=[rng.uniform(-1.5,1.5) for _ in range(3)]
        bound=rng.uniform(0,200);distance=rng.uniform(0,150000)
        if case%17==0:pos=origin[:];bound=181;distance=1
        if case%19==0:origin=[0,0,0];pos=[3,100 if mode<0 else 0,4];distance=25;bound=181
        if case%23==0:facing=[0,0,0];bound=91
        p,o,f=[struct.pack('<3f',*v) for v in (pos,origin,facing)]
        u.mem_write(obj+16,p);u.mem_write(stack,bytes(512))
        u.mem_write(stack+0x1c,o);u.mem_write(stack+0x10,f)
        u.mem_write(stack+0x34,struct.pack('<3f',0,1,0))
        u.mem_write(stack+0x150,struct.pack('<d',bound));u.mem_write(stack+0x130,struct.pack('<d',distance))
        u.mem_write(stack+0x128,struct.pack('<I',0xdeadbeef));u.mem_write(0x500484+slot*4,struct.pack('<I',obj))
        u.mem_write(0x4f89d0,struct.pack('<i',mode))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_ECX,obj);u.reg_write(UC_X86_REG_ESI,slot*2)
        u.emu_start(0x4b7560,0x4b719b,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4b719b
        aim=Aim(bound,distance,999)
        rc=fn(c.create_string_buffer(p),c.create_string_buffer(o),c.create_string_buffer(f),mode,slot,c.byref(aim))
        wanted=u.mem_read(stack+0x148,1)[0]
        assert rc==wanted,(case,rc,wanted)
        actual=struct.unpack('<d',u.mem_read(stack+0x150,8))[0]
        error=abs(aim.angle_limit-actual);max_error=max(max_error,error)
        assert math.isclose(aim.angle_limit,actual,rel_tol=0,abs_tol=1e-12),(case,aim.angle_limit,actual)
        if not wanted:assert aim.angle_limit==bound
        assert aim.distance_squared_limit==distance and aim.selected==(slot if wanted else 999)
        accepted+=wanted
    return dict(cases=4096,accepted=accepted,status='pass',max_angle_error=max_error,double_precision_fpatan_results=rounded,scope='Original4b7560 and angle helpers; observation hooks only. Decisions exact in these cases; scores limited by emulator FPATAN precision, not bit-exact proof at all boundaries.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),sort_keys=True))
