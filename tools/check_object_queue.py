"""Compare original427870 insertion and427920 clear, replacing allocation only."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Entry(c.Structure):
    _fields_=[('owner',c.c_uint64),('object',c.c_uint64),('position',c.c_float*3),('flags',c.c_uint32),('known',c.c_uint8)]
class Queue(c.Structure):
    _fields_=[('entries',c.POINTER(Entry)),('count',c.c_size_t),('capacity',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+32768;stop=base+60000;u.mem_map(base,65536)
    def put(a,v):u.mem_write(a,struct.pack('<I',v))
    def read(a):return struct.unpack('<I',u.mem_read(a,4))[0]
    put(0x4fda64,stop+16);put(0x4fda6c,stop+32);put(0x5b684c,0)
    allocated={};freed=set();cursor=base;allocations=0;clears=0
    def hook(uc,address,size,data):
        nonlocal cursor,allocations
        if address not in (stop+16,stop+32):return
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==stop+16:
            assert read(sp+4)==28
            ptr=cursor;cursor+=32;assert cursor<base+16000
            allocated[ptr]=True;u.mem_write(ptr,b'\xa5'*28);uc.reg_write(UC_X86_REG_EAX,ptr);allocations+=1
        else:
            ptr=read(sp+4);assert ptr in allocated and ptr not in freed;freed.add(ptr)
        uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=c.CDLL(str(library.resolve()));add=lib.messiah_object_queue_add;clear=lib.messiah_object_queue_clear
    add.argtypes=[c.POINTER(Queue),c.c_uint64,c.c_uint64,c.POINTER(c.c_float),c.c_uint32];clear.argtypes=[c.POINTER(Queue)]
    entries=(Entry*128)();q=Queue(entries,0,128);rng=random.Random(427870)
    def run(address,args):
        u.mem_write(stack,struct.pack('<'+'I'*(len(args)+1),stop,*args));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(address,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
    for case in range(4096):
        if case%97==96:
            run(0x427920,[]);clear(c.byref(q));assert not read(0x5b684c) and not q.count
            assert set(allocated)==freed;allocated.clear();freed.clear();cursor=base;clears+=1
        owner=rng.getrandbits(32);obj=rng.randrange(24);flags=rng.getrandbits(32)
        position=(c.c_float*3)();bits=struct.pack('<III',*[rng.getrandbits(32) for _ in range(3)]);c.memmove(position,bits,12)
        known=case%3!=0;u.mem_write(base+20000,bits)
        run(0x427870,[owner,obj,base+20000 if known else 0,flags]);assert not add(c.byref(q),owner,obj,position if known else None,flags)
        ptr=read(0x5b684c);i=0
        while ptr:
            assert i<q.count and ptr in allocated and ptr not in freed
            e=q.entries[i];assert (e.owner,e.object,e.flags)==(read(ptr),read(ptr+4),read(ptr+20))
            assert bytes(u.mem_read(ptr+8,12))==(bytes(e.position) if e.known else b'\xa5'*12)
            ptr=read(ptr+24);i+=1
        assert i==q.count
    run(0x427920,[]);clear(c.byref(q));assert set(allocated)==freed and not read(0x5b684c) and not q.count
    return dict(result='PASS',insertions=4096,allocations=allocations,clears=clears+1,scope='Full427870/427920 with bounded allocator/free hooks only. Ordered first-wins object dedup, arbitrary float bits, absent position stays uninitialized in original, clear/reinsert. No queue consumer or playback proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
