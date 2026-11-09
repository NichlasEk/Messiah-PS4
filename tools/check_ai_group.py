"""Compare bounded native group statistics with original AI/group/attachment code."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from check_ai_init import AI
class Actor(c.Structure):
    _fields_=[('ai',c.POINTER(AI)),('flags',c.c_uint32),('type',c.c_uint8),('attached_next',c.c_size_t),('group_next',c.c_size_t)]
class Stats(c.Structure):
    _fields_=[('health',c.c_int32),('strength',c.c_int32),('balance',c.c_int32)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+100000;stop=base+120000
    u.mem_map(base,131072)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_ai_group_statistics
    fn.argtypes=[c.POINTER(Actor),c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Stats)]
    rng=random.Random(0x4b8660);nil=c.c_size_t(-1).value
    finite_balances=0
    for case in range(2048):
        n=rng.randrange(1,13);group_n=rng.randrange(1,n+1)
        states=(AI*n)();actors=(Actor*n)()
        distance=rng.choice([0.,100.,200.,rng.uniform(-1000,1000)])
        for i in range(n):
            state=states[i];state.valid=1
            rec=bytearray(444);grp=bytearray(64)
            for off,value in [(0x98,rng.choice([0,1,0xffffffff,rng.getrandbits(32)])),(0x9c,rng.randrange(-1000,1001)),(0xa0,rng.randrange(-1000,1001)),(0xa8,rng.getrandbits(32)),(0x160,rng.choice([0,1,2,4,0x6001,0x80000000])),(0x168,rng.choice([0,1,2,4,0x80000000]))]:
                struct.pack_into('<I',rec,off,value&0xffffffff)
            struct.pack_into('<I',grp,0,group_n-1);struct.pack_into('<f',grp,0x18,distance)
            state.record[:]=rec;state.group[:]=grp
            attached=i+1 if i+1<n and rng.randrange(2) else nil
            group_next=i+1 if i+1<group_n else nil
            flags=rng.getrandbits(32);kind=rng.choice([0,8,16,24])
            actors[i]=Actor(c.pointer(state),flags,kind,attached,group_next)
            addr=base+4096*i;ai=addr+1024;group=addr+2048
            ar=bytearray(1024);struct.pack_into('<I',ar,8,flags);ar[0x18d]=kind
            for off,target in [(0x258,ai),(0x230,0 if attached==nil else base+4096*attached),(0x270,base+4096*(i+1) if i+1<n else 0)]:struct.pack_into('<I',ar,off,target)
            struct.pack_into('<I',rec,0x17a,group)
            struct.pack_into('<I',rec,0x182,0 if group_next==nil else base+4096*group_next)
            u.mem_write(addr,bytes(ar));u.mem_write(ai,bytes(rec));u.mem_write(group,bytes(grp))
        u.mem_write(0x5d25b4,struct.pack('<I',base))
        for entry,arg in [(0x4b8530,base+1024),(0x4b8660,base)]:
            u.mem_write(stack,struct.pack('<II',stop,arg));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(entry,stop,count=100000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
        group=bytes(u.mem_read(base+2048,64));expected=tuple(struct.unpack_from('<i',group,o)[0] for o in (0x34,0x2c,0x30))
        finite_balances+=expected[2]!=10000
        out=Stats();before=bytes(states)
        assert fn(actors,n,0,10000,c.byref(out))==0
        assert (out.health,out.strength,out.balance)==expected,(case,expected,tuple(getattr(out,f) for f in ('health','strength','balance')))
        assert bytes(states)==before
        saved=bytes(out)
        assert fn(actors,n,0,0,c.byref(out))==-2 and bytes(out)==saved
        actors[0].group_next=0
        assert fn(actors,n,0,100,c.byref(out))==-2 and bytes(out)==saved
    assert finite_balances>0
    return dict(result='PASS',cases=2048,finite_balances=finite_balances,scope='Original4b8530 and4b8660 with real4b8590, no hooks, explicit acyclic world/group/attachment snapshots; no complete AI update or target lifecycle.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
