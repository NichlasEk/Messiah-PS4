"""Compare regular camera clearance orchestration; only ray service is scripted."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
Ray=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_void_p,c.c_void_p,c.c_void_p,c.POINTER(c.c_uint32))
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768
    calls=[];native_calls=[];responses=[];newflags=[]
    def hook(uc,address,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<12I',uc.mem_read(sp,48))
        ret,out,scene,start,end,prepared,iterations,unused,flagptr,unused2,mode,extra=args
        assert scene==prepared==unused==unused2==0 and iterations==1 and (mode&255)==0 and (extra&255)==0
        incoming=struct.unpack('<I',uc.mem_read(flagptr,4))[0];index=len(calls)
        calls.append((bytes(uc.mem_read(start,12)),bytes(uc.mem_read(end,12)),incoming))
        uc.mem_write(out,responses[index]);uc.mem_write(flagptr,struct.pack('<I',incoming|newflags[index]))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=0x42b0d0,end=0x42b0d0)
    @Ray
    def ray(context,start,end,out,flags):
        index=len(native_calls);native_calls.append((c.string_at(start,12),c.string_at(end,12),flags[0]))
        c.memmove(out,responses[index],12);flags[0]|=newflags[index];return 0
    fn=c.CDLL(str(library.resolve())).messiah_camera_clearance
    fn.argtypes=[c.c_void_p,c.c_float,c.c_uint8,Ray,c.c_void_p,c.c_void_p,c.POINTER(c.c_uint32)]
    rng=random.Random(4_000_001);counts=[0,0,0]
    for case in range(4096):
        desired=struct.pack('<3f',*[rng.uniform(-10000,10000) for _ in range(3)])
        clearance=0 if case%4==0 else rng.uniform(-1000,1000);skip=case%2
        if case%8==0:skip=1
        responses[:]=[struct.pack('<3f',*[rng.uniform(-10000,10000) for _ in range(3)]) for _ in range(2)]
        newflags[:]=[0 if case%3==0 else 1<<rng.randrange(24),0 if case%5==0 else 1<<rng.randrange(24)]
        calls.clear();native_calls.clear()
        u.mem_write(base+0x4c,desired);u.mem_write(base+0x1c4,struct.pack('<f',clearance));u.mem_write(0x5d2574,struct.pack('<I',skip));u.mem_write(stack+0x30,bytes(8))
        u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4beca1,0x4bedff,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x4bedff
        out=c.create_string_buffer(12);flags=c.c_uint32(0xdeadbeef)
        assert fn(c.create_string_buffer(desired),clearance,skip,ray,None,out,c.byref(flags))==0
        assert calls==native_calls,(case,calls,native_calls)
        assert out.raw==bytes(u.mem_read(stack+0x38,12)),case
        assert flags.value==struct.unpack('<I',u.mem_read(stack+0x34,4))[0]
        counts[len(calls)]+=1
    # A second-query failure must not publish the first query's correction.
    failures=[]
    @Ray
    def failure(context,start,end,out,flags):
        failures.append(1)
        if len(failures)==2:return -2
        c.memmove(out,start,12);flags[0]=1;return 0
    out=c.create_string_buffer(bytes([0x5a])*12,12);flags=c.c_uint32(77)
    assert fn(c.create_string_buffer(desired),10,0,failure,None,out,c.byref(flags))==-2
    assert len(failures)==2 and out.raw==bytes([0x5a])*12 and flags.value==77
    return dict(result='PASS',cases=4096,zero_one_two_ray_cases=counts,scope='Original4beca1..4bedff, only42b0d0 ray responses scripted. Exact ray arguments, flag carry, corrected position and zero-clearance gate. Native late failure atomicity. Not original collision geometry or alternative negative-mode branch proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
