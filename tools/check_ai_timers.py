"""Compare actor timers and target-check gate with original x86 functions."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Entry(c.Structure):
    _fields_=[('key',c.c_uint32),('deadline',c.c_int32)]
class Timers(c.Structure):
    _fields_=[('entries',c.POINTER(Entry)),('count',c.c_size_t),('capacity',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base;stack=base+32768;stop=base+60000;allocator=stop+16;heap=base+65536
    u.mem_map(base,131072);u.mem_write(allocator,b'\xc3');u.mem_write(0x4fda64,struct.pack('<I',allocator))
    allocated=0;gate=[]
    def hook(uc,address,size,unused):
        nonlocal allocated
        if address==allocator:
            esp=uc.reg_read(UC_X86_REG_ESP);assert struct.unpack('<I',uc.mem_read(esp+4,4))[0]==12
            uc.reg_write(UC_X86_REG_EAX,heap+allocated*16);allocated+=1
        elif address in (0x4b79eb,0x4b7aa2):
            gate.append(address==0x4b79eb);uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,hook)
    lib=c.CDLL(str(library.resolve()));lib.messiah_ai_timer_set.argtypes=[c.POINTER(Timers),c.c_uint32,c.c_int32]
    lib.messiah_ai_timer_get.argtypes=[c.POINTER(Timers),c.c_uint32,c.POINTER(c.c_int32)]
    lib.messiah_ai_target_check_due.argtypes=[c.POINTER(Timers),c.c_uint32,c.c_uint32,c.c_uint8,c.POINTER(c.c_int)]
    entries=(Entry*128)();timers=Timers(entries,0,128);rng=random.Random(0x44d910)
    def run(entry,args):
        u.mem_write(stack,struct.pack('<'+'I'*(len(args)+1),stop,*(a&0xffffffff for a in args)))
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(entry,stop,count=10000)
    for case in range(2048):
        key=rng.choice([0,0xffffffff,0x80000000,rng.randrange(64)])
        deadline=rng.choice([-2147483648,-1,0,2147483647,rng.randrange(-2147483648,2147483648)])
        run(0x44d910,[actor,key,deadline]);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not lib.messiah_ai_timer_set(c.byref(timers),key,deadline)
        head=struct.unpack('<I',u.mem_read(actor+0x220,4))[0];original=[];ptr=head
        while ptr:
            k,d,ptr=struct.unpack('<IiI',u.mem_read(ptr,12));original.append((k,d))
            assert len(original)<=128
        assert original==[(e.key,e.deadline) for e in entries[:timers.count]]
        query=key if case%2 else rng.getrandbits(32)
        run(0x44d8d0,[head,query]);assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=c.c_int32(u.reg_read(UC_X86_REG_EAX)).value;actual=c.c_int32()
        assert not lib.messiah_ai_timer_get(c.byref(timers),query,c.byref(actual)) and actual.value==expected
        time=rng.choice([deadline&0xffffffff,0,0x80000000,0xffffffff,rng.getrandbits(32)])
        force=rng.choice([0,0,0,1,255]);u.mem_write(actor+0x190,struct.pack('<I',time));gate.clear()
        run(0x4b79b0,[actor,query,10,force]);assert len(gate)==1
        due=c.c_int()
        assert not lib.messiah_ai_target_check_due(c.byref(timers),query,time,force,c.byref(due))
        assert bool(due.value)==gate[0]
    return dict(result='PASS',cases=2048,allocated=allocated,scope='Original44d910 allocation hook only;44d8d0 real traversal;4b79b0 gate stopped before RNG/scheduling. No target selection or visibility.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
