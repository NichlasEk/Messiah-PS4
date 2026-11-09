"""Compare alternative camera collision orchestration with scripted collision services."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_camera_clearance_rays import Ray
class Contact(c.Structure):
    _fields_=[('position',c.c_float*3),('direction',c.c_float*3),('scale',c.c_float),('fraction',c.c_float),('flags',c.c_uint32)]
Sweep=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_void_p,c.c_void_p,c.POINTER(Contact))
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768
    calls=[];native_calls=[];responses=[];bits=[];contact=Contact()
    def hook(uc,address,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==0x42a270:
            args=struct.unpack('<14I',uc.mem_read(sp,56));ret,out,scene,start,end,radius,prepared,iterations,aux,mode,flagptr,extra,cache1,cache2=args
            assert scene==prepared==aux==extra==0 and radius==0x40a00000 and iterations==1 and (mode&255)==1 and (cache1&255)==(cache2&255)==0
            assert struct.unpack('<I',uc.mem_read(flagptr,4))[0]==0
            calls.append(('sweep',bytes(uc.mem_read(start,12)),bytes(uc.mem_read(end,12))))
            uc.mem_write(out,bytes(contact.position));uc.mem_write(flagptr,struct.pack('<I',contact.flags))
            uc.mem_write(0x5b1934,struct.pack('<f',contact.fraction));uc.mem_write(0x5b195c,bytes(contact.direction));uc.mem_write(0x5b1968,struct.pack('<f',contact.scale))
        else:
            args=struct.unpack('<12I',uc.mem_read(sp,48));ret,out,scene,start,end,prepared,iterations,unused,flagptr,extra,mode,cache=args
            assert scene==prepared==unused==extra==0 and iterations==1 and (mode&255)==(cache&255)==0
            incoming=struct.unpack('<I',uc.mem_read(flagptr,4))[0];index=len(calls)-1
            calls.append(('ray',bytes(uc.mem_read(start,12)),bytes(uc.mem_read(end,12)),incoming))
            uc.mem_write(out,responses[index]);uc.mem_write(flagptr,struct.pack('<I',incoming|bits[index]))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=0x42a270,end=0x42a270);u.hook_add(UC_HOOK_CODE,hook,begin=0x42b0d0,end=0x42b0d0)
    @Sweep
    def sweep(context,start,end,out):
        native_calls.append(('sweep',c.string_at(start,12),c.string_at(end,12)));c.memmove(out,c.byref(contact),c.sizeof(contact));return 0
    @Ray
    def ray(context,start,end,out,flags):
        index=len(native_calls)-1;native_calls.append(('ray',c.string_at(start,12),c.string_at(end,12),flags[0]))
        c.memmove(out,responses[index],12);flags[0]|=bits[index];return 0
    fn=c.CDLL(str(library.resolve())).messiah_camera_obstacle_clearance
    fn.argtypes=[c.c_void_p]*4+[c.c_float,c.c_uint8,Sweep,Ray,c.c_void_p,c.c_void_p,c.c_void_p,c.POINTER(c.c_uint32)]
    rng=random.Random(4_000_002);counts=[0,0,0];shifted=0
    def vec():return struct.pack('<3f',*[rng.uniform(-10000,10000) for _ in range(3)])
    for case in range(4096):
        desired,reference,offset,target=[vec() for _ in range(4)]
        clearance=0 if case%4==0 else rng.uniform(-1000,1000);skip=case%2 if case%8 else 1
        contact.position[:]=struct.unpack('<3f',vec());contact.direction[:]=[rng.uniform(-1,1) for _ in range(3)]
        contact.scale=rng.uniform(0,1000);contact.fraction=rng.choice([0,0.249999,0.25,0.5,1]);contact.flags=rng.randrange(256)
        responses[:]=[vec(),vec()];bits[:]=[0 if case%3==0 else 1<<rng.randrange(24),0 if case%5==0 else 1<<rng.randrange(24)]
        calls.clear();native_calls.clear()
        for address,value in [(base+0x4c,desired),(base+0x34,reference),(base+0x64,target),(0x7fdd8c,offset)]:u.mem_write(address,value)
        u.mem_write(base+0x1c4,struct.pack('<f',clearance));u.mem_write(0x5d2574,struct.pack('<I',skip));u.mem_write(stack+0x30,bytes(8))
        u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4bf35d,0x4bedff,count=1500);assert u.reg_read(UC_X86_REG_EIP)==0x4bedff
        corrected=c.create_string_buffer(12);adjusted=c.create_string_buffer(12);flags=c.c_uint32(77)
        assert fn(*(c.create_string_buffer(v) for v in [desired,reference,offset,target]),clearance,skip,sweep,ray,None,corrected,adjusted,c.byref(flags))==0
        assert calls==native_calls,(case,calls,native_calls)
        assert corrected.raw==bytes(u.mem_read(stack+0x38,12)),case
        assert adjusted.raw==bytes(u.mem_read(base+0x64,12)),case
        assert flags.value==struct.unpack('<I',u.mem_read(stack+0x30,4))[0]
        counts[len(calls)-1]+=1;shifted+=contact.fraction<0.25
    @Sweep
    def fail(context,start,end,out):return -2
    corrected=c.create_string_buffer(bytes([0x5a])*12,12);adjusted=c.create_string_buffer(bytes([0x6a])*12,12);flags=c.c_uint32(77)
    assert fn(*(c.create_string_buffer(v) for v in [desired,reference,offset,target]),10,0,fail,ray,None,corrected,adjusted,c.byref(flags))==-2
    assert corrected.raw==bytes([0x5a])*12 and adjusted.raw==bytes([0x6a])*12 and flags.value==77
    return dict(result='PASS',cases=4096,zero_one_two_vertical_rays=counts,target_shift_cases=shifted,scope='Original4bf35d through regular clearance4bedff. Sphere42a270 and rays42b0d0 scripted, exact arguments/output position/current target/flags. Includes fraction .25 boundary. No original geometry internals or live camera mode selection proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
