"""Compare complete4b79b0 scheduling/dispatch with real timer and queue code."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_ai_timers import Entry,Timers
from check_ai_queue import Work,Queue,Run
from check_ai_schedule import Schedule

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base;timer=base+4096;job=base+8192;heap=base+12288;stack=base+32768;stop=base+60000;alloc=stop+16
    u.mem_map(base,65536);u.mem_write(alloc,b'\xc3');u.mem_write(0x4fda64,struct.pack('<I',alloc))
    fresh=heap;original_calls=[];native_calls=[]
    def hook(uc,address,size,unused):
        nonlocal fresh
        if address==alloc:
            sp=uc.reg_read(UC_X86_REG_ESP);n=struct.unpack('<I',uc.mem_read(sp+4,4))[0];assert n in (12,16)
            uc.reg_write(UC_X86_REG_EAX,fresh);fresh+=16
        elif address==0x4b7ab0:
            sp=uc.reg_read(UC_X86_REG_ESP);ret,a,arg=struct.unpack('<IIi',uc.mem_read(sp,12))
            original_calls.append((a,arg));uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    @Run
    def run(ctx,work):
        w=work.contents;native_calls.append((w.actor,w.argument));assert w.kind==201;return 0
    fn=c.CDLL(str(library.resolve())).messiah_ai_target_schedule_dispatch
    fn.argtypes=[c.POINTER(Timers),c.POINTER(Queue),c.POINTER(c.c_uint32),c.c_size_t,c.c_uint32,c.c_uint32,c.c_uint32,c.c_int32,c.c_uint8,Run,c.c_void_p,c.POINTER(Schedule)]
    rng=random.Random(0x4b79b0);immediate=queued=skipped=0
    for case in range(4096):
        present=case%3!=0;key=rng.getrandbits(32);deadline=rng.randrange(-2147483648,2147483648)
        time=rng.choice([deadline&0xffffffff,0,0xffffffff,rng.getrandbits(32)])
        interval=rng.randrange(-2147483648,2147483648);force=rng.choice([0,0,1,255]);seed=rng.getrandbits(32)
        existing=case%3;old_actor=actor if existing==1 else actor+1024;old_arg=-77
        u.mem_write(actor+0x220,struct.pack('<I',timer if present else 0));u.mem_write(timer,struct.pack('<IiI',key,deadline,0))
        u.mem_write(actor+0x190,struct.pack('<I',time));u.mem_write(0x4fb020,struct.pack('<I',seed))
        u.mem_write(0x7fd9f8,struct.pack('<I',job if existing else 0));u.mem_write(job,struct.pack('<IiII',old_actor,old_arg,0x4b7ab0,0))
        fresh=heap;original_calls.clear();native_calls.clear()
        u.mem_write(stack,struct.pack('<IIIII',stop,actor,key,interval&0xffffffff,force));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4b79b0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        entries=(Entry*2)();entries[0]=Entry(key,deadline);timers=Timers(entries,int(present),2)
        jobs=(Work*2)();jobs[0]=Work(old_actor,old_arg,201);q=Queue(jobs,int(bool(existing)),2)
        state=c.c_uint32(seed);out=Schedule()
        assert not fn(c.byref(timers),c.byref(q),c.byref(state),actor,201,key,time,interval,force,run,None,c.byref(out))
        assert original_calls==native_calls
        assert state.value==struct.unpack('<I',u.mem_read(0x4fb020,4))[0]
        ptr=struct.unpack('<I',u.mem_read(actor+0x220,4))[0];original_timers=[]
        while ptr:
            k,d,ptr=struct.unpack('<IiI',u.mem_read(ptr,12));original_timers.append((k,d));assert len(original_timers)<=2
        assert original_timers==[(e.key,e.deadline) for e in entries[:timers.count]]
        ptr=struct.unpack('<I',u.mem_read(0x7fd9f8,4))[0];original_jobs=[]
        while ptr:
            a,arg,callback,ptr=struct.unpack('<IiII',u.mem_read(ptr,16));assert callback==0x4b7ab0
            original_jobs.append((a,arg));assert len(original_jobs)<=2
        assert original_jobs==[(w.actor,w.argument) for w in jobs[:q.count]]
        immediate+=bool(out.immediate);queued+=bool(out.due and not out.immediate);skipped+=not out.due
    return dict(result='PASS',cases=4096,immediate=immediate,queued=queued,skipped=skipped,scope='Complete original4b79b0 with real RNG, timers and4b7870 queue; allocation and immediate search callback substituted. Does not verify target search.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
