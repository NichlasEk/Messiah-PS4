"""Type1 timer/control path with real timer lookup/update; actor creation and allocation intercepted."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_ai_timers import Entry,Timers

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;model=actor+1024;matrix=actor+2048;op=actor+4096;entry=actor+8192;new=entry+16;frame=actor+49152;stack=frame-8192;allocator=actor+60000;u.mem_map(actor,65536)
    u.mem_write(allocator,b'\xc3');u.mem_write(0x4fda64,struct.pack('<I',allocator))
    original_calls=0
    def hook(uc,address,size,ctx):
        nonlocal original_calls
        if address==allocator:uc.reg_write(UC_X86_REG_EAX,new)
        else:
            original_calls+=1;sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
            uc.reg_write(UC_X86_REG_EAX,delay&0xffffffff);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=allocator,end=allocator);u.hook_add(UC_HOOK_CODE,hook,begin=0x44fcd0,end=0x44fcd0)
    cbtype=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(c.c_int32));native_calls=0
    @cbtype
    def create(ctx,out):
        nonlocal native_calls
        native_calls+=1;out[0]=delay;return 0
    fn=c.CDLL(str(library.resolve())).messiah_actor_timed_create
    fn.argtypes=[c.POINTER(Timers),c.c_uint32,c.c_uint32,c.POINTER(c.c_uint32),cbtype,c.c_void_p]
    rng=random.Random(451403);created=zero=0
    for case in range(8192):
        key=rng.getrandbits(32);present=case%2;oldkey=key if present else key^1
        deadline=rng.choice([-2147483648,-1,0,2147483647,rng.randrange(-2147483648,2147483648)])
        now=rng.choice([deadline&0xffffffff,0,1,0x7fffffff,0x80000000,0xffffffff,rng.getrandbits(32)])
        delay=rng.choice([0,0,-128,-1,1,127,rng.randrange(-128,128)])
        flags=c.c_uint32(rng.getrandbits(32));items=(Entry*2)(Entry(oldkey,deadline));timers=Timers(items,1,2)
        u.mem_write(actor,bytes(0x280));u.mem_write(actor+8,struct.pack('<I',flags.value));u.mem_write(actor+0x10,struct.pack('<I',model));u.mem_write(model+0x4c,struct.pack('<I',matrix))
        u.mem_write(actor+0x190,struct.pack('<I',now));u.mem_write(actor+0x220,struct.pack('<I',entry));u.mem_write(entry,struct.pack('<IiI',oldkey,deadline,0))
        u.mem_write(op,bytes(32));u.mem_write(op+24,struct.pack('<I',key));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',op))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,frame);original_calls=native_calls=0
        u.emu_start(0x4512c0,0x45ea56,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not fn(c.byref(timers),key,now,c.byref(flags),create,None)
        assert native_calls==original_calls and flags.value==struct.unpack('<I',u.mem_read(actor+8,4))[0],case
        ptr=struct.unpack('<I',u.mem_read(actor+0x220,4))[0];entries=[]
        while ptr:
            k,d,ptr=struct.unpack('<IiI',u.mem_read(ptr,12));entries.append((k,d));assert len(entries)<=2
        assert entries==[(e.key,e.deadline) for e in items[:timers.count]],case
        created+=original_calls;zero+=original_calls and delay==0
    return dict(result='PASS',cases=8192,constructor_calls=created,zero_return_creations=zero,scope='4512c0..45ea56 normal model branch, real44d8d0/44d910, allocator and44fcd0 intercepted. Signed gate, flags, wrapping deadline and list insertion match. No constructor effects, special type transforms or gameplay.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
