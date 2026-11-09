"""Compare original target-check scheduling prefix including real CRT randomness."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from check_ai_timers import Entry,Timers
class Schedule(c.Structure):
    _fields_=[('random_state',c.c_uint32),('deadline',c.c_int32),('due',c.c_uint8),('immediate',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base;node=base+4096;fresh=base+8192;stack=base+32768;stop=base+60000;allocator=stop+16
    u.mem_map(base,65536);u.mem_write(allocator,b'\xc3');u.mem_write(0x4fda64,struct.pack('<I',allocator))
    reached=[]
    def hook(uc,address,size,unused):
        if address==allocator:
            sp=uc.reg_read(UC_X86_REG_ESP);assert struct.unpack('<I',uc.mem_read(sp+4,4))[0]==12
            uc.reg_write(UC_X86_REG_EAX,fresh)
        elif address in (0x4b7a6e,0x4b7aa2):reached.append(address==0x4b7a6e);uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_ai_target_schedule_prepare
    fn.argtypes=[c.POINTER(Timers),c.c_uint32,c.c_uint32,c.c_int32,c.c_uint8,c.c_uint32,c.POINTER(Schedule)]
    rng=random.Random(0x4b79b0);due_count=0;forced=0
    for case in range(4096):
        present=case%3!=0;key=rng.getrandbits(32);deadline=rng.randrange(-2147483648,2147483648)
        time=rng.choice([deadline&0xffffffff,0,0x80000000,0xffffffff,rng.getrandbits(32)])
        interval=rng.choice([0,1,10,-1,2147483647,-2147483648,rng.randrange(-2147483648,2147483648)])
        force=rng.choice([0,0,0,1,255]);seed=rng.getrandbits(32)
        u.mem_write(actor+0x220,struct.pack('<I',node if present else 0));u.mem_write(node,struct.pack('<IiI',key,deadline,0))
        u.mem_write(actor+0x190,struct.pack('<I',time));u.mem_write(0x4fb020,struct.pack('<I',seed))
        u.mem_write(stack,struct.pack('<IIIIII',stop,actor,key,interval&0xffffffff,force,0));u.reg_write(UC_X86_REG_ESP,stack)
        reached.clear();u.emu_start(0x4b79b0,stop,count=10000);assert len(reached)==1
        entry=Entry(key,deadline);timers=Timers(c.pointer(entry),int(present),1);before=bytes(entry)
        out=Schedule();assert not fn(c.byref(timers),key,time,interval,force,seed,c.byref(out))
        assert bytes(entry)==before and timers.count==int(present)
        assert out.due==reached[0] and out.immediate==bool(reached[0] and force)
        expected_seed=struct.unpack('<I',u.mem_read(0x4fb020,4))[0]
        ptr=struct.unpack('<I',u.mem_read(actor+0x220,4))[0]
        expected_deadline=struct.unpack('<i',u.mem_read(ptr+4,4))[0] if ptr else -1
        assert out.random_state==expected_seed and out.deadline==expected_deadline,(case,out.deadline,expected_deadline)
        due_count+=out.due;forced+=out.immediate
    return dict(result='PASS',cases=4096,due=due_count,forced=forced,scope='Original4b79b0 through real RNG4c8bd0/4dd3f5 and timer write, only allocation hooked; stopped before immediate/queued target search.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
