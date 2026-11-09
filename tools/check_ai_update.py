"""Compare complete original AIupdateAIvars with native explicit-world update."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from check_ai_init import AI
class Actor(c.Structure):
    _fields_=[('ai',c.POINTER(AI)),('flags',c.c_uint32),('type',c.c_uint8),('attached_next',c.c_size_t),('group_next',c.c_size_t)]
class Update(c.Structure):
    _fields_=[('state',AI),('reset_target',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+100000;stop=base+120000
    u.mem_map(base,131072)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_ai_update
    fn.argtypes=[c.POINTER(Actor),c.c_size_t,c.c_size_t,c.c_int16,c.c_int16,c.c_size_t,c.c_size_t,c.POINTER(c.c_float*3),c.POINTER(Actor),c.c_size_t,c.c_size_t,c.POINTER(Update)]
    rng=random.Random(0x4b8660);nil=c.c_size_t(-1).value
    target_resets=0
    for case in range(2048):
        n=rng.randrange(1,13);group_n=rng.randrange(1,n+1)
        states=(AI*n)();actors=(Actor*n)();scratch=(Actor*n)()
        positions=((c.c_float*3)*n)(*((c.c_float*3)(*(rng.uniform(-10000,10000) for _ in range(3))) for _ in range(n)))
        target=rng.choice([nil,*range(n)]);group_target=rng.choice([nil,*range(n)])
        health=rng.randrange(-32768,32768);header_health=rng.choice([-32768,-1,1,100,32767])
        distance=rng.choice([0.,100.,200.,rng.uniform(-1000,1000)])
        for i in range(n):
            state=states[i];state.valid=1
            rec=bytearray(444);grp=bytearray(64)
            for off,value in [(0x98,rng.choice([0,1,0xffffffff,rng.getrandbits(32)])),(0x9c,rng.randrange(-1000,1001)),(0xa0,rng.randrange(-1000,1001)),(0xa8,rng.getrandbits(32)),(0x160,rng.choice([0,1,2,4,0x6001,0x80000000])),(0x168,rng.choice([0,1,2,4,0x80000000]))]:
                struct.pack_into('<I',rec,off,value&0xffffffff)
            struct.pack_into('<I',grp,0,group_n-1);struct.pack_into('<f',grp,0x18,distance)
            rec[0x178]=case%4!=0
            for off in (4,8,0xc,0x14,0x164):struct.pack_into('<I',rec,off,rng.getrandbits(32))
            struct.pack_into('<f',rec,0x6c,rng.uniform(-1e8,1e8))
            struct.pack_into('<f',rec,0x34,distance)
            state.record[:]=rec;state.group[:]=grp
            attached=i+1 if i+1<n and rng.randrange(2) else nil
            group_next=i+1 if i+1<group_n else nil
            flags=rng.getrandbits(32);kind=rng.choice([0,8,16,24])
            actors[i]=Actor(c.pointer(state),flags,kind,attached,group_next)
            addr=base+4096*i;ai=addr+1024;group=addr+2048
            ar=bytearray(1024);ar[0x18:0x24]=bytes(positions[i]);struct.pack_into('<h',ar,0x1dc,health);struct.pack_into('<I',ar,0x14,addr+3072);u.mem_write(addr+3072+28,struct.pack('<h',header_health));struct.pack_into('<I',ar,8,flags);ar[0x18d]=kind
            for off,address in [(0x258,ai),(0x230,0 if attached==nil else base+4096*attached),(0x270,base+4096*(i+1) if i+1<n else 0)]:struct.pack_into('<I',ar,off,address)
            struct.pack_into('<I',rec,0x17a,group)
            struct.pack_into('<I',rec,0x182,0 if group_next==nil else base+4096*group_next)
            if i==0:
                struct.pack_into('<I',rec,0x1c,0 if target==nil else base+4096*target)
                struct.pack_into('<I',grp,8,0 if group_target==nil else base+4096*group_target)
            u.mem_write(addr,bytes(ar));u.mem_write(ai,bytes(rec));u.mem_write(group,bytes(grp))
        u.mem_write(0x5d25b4,struct.pack('<I',base))
        u.mem_write(stack,struct.pack('<II',stop,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4b9850,stop,count=100000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        out=Update();before=bytes(states)
        assert not fn(actors,n,0,health,header_health,target,group_target,positions,scratch,n,10000,c.byref(out))
        expected=bytearray(u.mem_read(base+1024,444));expected[0x17a:0x17e]=bytes(4);expected[0x182:0x186]=bytes(4);expected[0x1c:0x20]=bytes(4)
        expected_group=bytearray(u.mem_read(base+2048,64));expected_group[8:12]=bytes(4)
        assert bytes(out.state.record)==expected,('record',case)
        assert bytes(out.state.group)==expected_group,('group',case,[(i,a,b) for i,(a,b) in enumerate(zip(out.state.group,expected_group)) if a!=b])
        expected_reset=target if case%4 and target!=nil else nil
        assert out.reset_target==expected_reset
        target_resets+=out.reset_target!=nil
        if expected_reset not in (nil,0):
            assert bytes(u.mem_read(base+4096*expected_reset+1024+0x14,4))==bytes(4)
        assert bytes(states)==before
        saved=bytes(out)
        assert fn(actors,n,0,health,0,target,group_target,positions,scratch,n,10000,c.byref(out))==-1 and bytes(out)==saved
    return dict(result='PASS',cases=2048,target_resets=target_resets,scope='Complete original4b9850 with real group, attachment and distance helpers, no hooks; explicit AI-only world, no target acquisition or scheduler.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
