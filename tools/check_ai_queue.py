"""Compare owned AI work queue with original insertion and one-item dispatch."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Work(c.Structure):
    _fields_=[('actor',c.c_size_t),('argument',c.c_int32),('kind',c.c_uint32)]
class Queue(c.Structure):
    _fields_=[('entries',c.POINTER(Work)),('count',c.c_size_t),('capacity',c.c_size_t)]
Run=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(Work))
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+32768;stop=base+60000;alloc=stop+16;free=stop+32;callback=stop+64;actors=base+65536;heap=base+131072
    u.mem_map(base,262144)
    for addr in (alloc,free,callback,callback+16):u.mem_write(addr,b'\xc3')
    u.mem_write(0x4fda64,struct.pack('<I',alloc));u.mem_write(0x4fda6c,struct.pack('<I',free));u.mem_write(0x7fd9f8,bytes(4))
    allocations=0;freed=[];original_calls=[];native_calls=[]
    def hook(uc,address,size,unused):
        nonlocal allocations
        if address not in (alloc,free,callback,callback+16):return
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==alloc:
            assert struct.unpack('<I',uc.mem_read(sp+4,4))[0]==16
            uc.reg_write(UC_X86_REG_EAX,heap+allocations*16);allocations+=1
        elif address==free:freed.append(struct.unpack('<I',uc.mem_read(sp+4,4))[0])
        else:
            actor,arg=struct.unpack('<Ii',uc.mem_read(sp+4,8))
            original_calls.append(((actor-actors)//1024,arg,(address-callback)//16+1))
    u.hook_add(UC_HOOK_CODE,hook)
    lib=c.CDLL(str(library.resolve()));lib.messiah_ai_work_push.argtypes=[c.POINTER(Queue),c.POINTER(Work)]
    lib.messiah_ai_work_step.argtypes=[c.POINTER(Queue),c.POINTER(c.c_size_t),c.c_size_t,c.c_size_t,Run,c.c_void_p]
    @Run
    def run(ctx,work):
        w=work.contents;native_calls.append((w.actor,w.argument,w.kind));return 0
    entries=(Work*32)();q=Queue(entries,0,32);rng=random.Random(0x4b7870);steps=0
    def execute(address,args):
        u.mem_write(stack,struct.pack('<'+'I'*(len(args)+1),stop,*(a&0xffffffff for a in args)))
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(address,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
    def compare():
        ptr=struct.unpack('<I',u.mem_read(0x7fd9f8,4))[0];items=[]
        while ptr:
            actor,arg,fn,ptr=struct.unpack('<IiII',u.mem_read(ptr,16))
            items.append(((actor-actors)//1024,arg,(fn-callback)//16+1));assert len(items)<=32
        assert items==[(w.actor,w.argument,w.kind) for w in entries[:q.count]]
    for case in range(4096):
        if rng.randrange(3):
            actor=rng.randrange(16);arg=rng.randrange(-2147483648,2147483648);kind=rng.randrange(1,3)
            w=Work(actor,arg,kind)
            execute(0x4b7870,[actors+actor*1024,arg,callback+(kind-1)*16])
            assert not lib.messiah_ai_work_push(c.byref(q),c.byref(w))
        else:
            live=rng.sample(range(16),rng.randrange(17))
            for i,actor in enumerate(live):u.mem_write(actors+actor*1024+0x270,struct.pack('<I',actors+live[i+1]*1024 if i+1<len(live) else 0))
            u.mem_write(0x5d25b4,struct.pack('<I',actors+live[0]*1024 if live else 0))
            head=struct.unpack('<I',u.mem_read(0x7fd9f8,4))[0];old_freed=len(freed)
            execute(0x4b7910,[head]);u.mem_write(0x7fd9f8,struct.pack('<I',u.reg_read(UC_X86_REG_EAX)))
            expected=0 if q.count else 1
            assert len(freed)-old_freed==(expected==0)
            arr=(c.c_size_t*len(live))(*live)
            assert lib.messiah_ai_work_step(c.byref(q),arr,len(live),32,run,None)==expected
            steps+=1
        compare();assert original_calls==native_calls
    return dict(result='PASS',operations=4096,steps=steps,callbacks=len(original_calls),allocations=allocations,scope='Original4b7870/4b7910 queue control; only allocator/free and job callbacks substituted. No actual target search or scheduler tick.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
