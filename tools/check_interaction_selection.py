"""Compare original44a0d0 selection up to44a314, without hooks or effects."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Candidate(c.Structure):
    _fields_=[('handle',c.c_uint64),('position',c.c_float*3),('mask',c.c_uint32)]+[(n,c.c_uint8) for n in ('type','scene','enabled','ai')]
class Selection(c.Structure):
    _fields_=[('selected',c.c_size_t),('point',c.c_double*3),('distance',c.c_double),('raised',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_ESI,UC_X86_REG_EDX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;heap=base+4096;stack=base+49152;reset=base+60000;u.mem_map(base,65536);u.mem_write(reset,b'\xdb\xe3')
    def put(a,v):u.mem_write(a,struct.pack('<I',v))
    fn=c.CDLL(str(library.resolve())).messiah_interaction_select
    fn.argtypes=[c.POINTER(Candidate),c.c_size_t,c.c_uint64,c.c_uint64,c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_uint32,c.c_uint8,c.c_int16,c.c_size_t,c.POINTER(Selection)]
    rng=random.Random(4400);absent=c.c_size_t(-1).value;selected=raised=0
    for case in range(8192):
        n=case%12;items=(Candidate*(n+1))();items[0].handle=base
        position=(c.c_float*3)(*[rng.uniform(-100,100) for _ in range(3)])
        matrix=(c.c_float*12)(*[rng.uniform(-1,1) for _ in range(12)])
        mask=rng.choice([0,4,8,16,128,160,255,-1,-128]);ai_class=rng.getrandbits(8);player=case%2
        excluded=rng.choice([0]+[heap+i*1024 for i in range(n)])
        u.mem_write(base+24,bytes(position));u.mem_write(base+0x78,bytes(matrix));put(base+0x258,base+1024);put(base+1024+0x160,ai_class)
        put(0x5d25b0,base);put(base+0x270,heap if n else 0);put(0x715398,base if player else 0)
        for i in range(n):
            a=items[i+1];a.handle=heap+i*1024;a.type=rng.choice([mask&255,rng.randrange(256)]);a.mask=rng.choice([0,rng.getrandbits(8)])
            a.scene=rng.choice([0,1,1]);a.enabled=rng.choice([0,1,1]);a.ai=rng.randrange(2)
            a.position[:]=[rng.uniform(-150,150) for _ in range(3)];p=a.handle
            u.mem_write(p+24,bytes(a.position));u.mem_write(p+0x18d,bytes([a.type]));put(p+0x234,p+800 if a.scene else 0)
            u.mem_write(p+800+22,bytes([a.enabled]));put(p+0x258,p+512 if a.ai else 0);put(p+512+0x168,a.mask)
            put(p+0x270,p+1024 if i+1<n else 0)
        u.mem_write(stack,struct.pack('<IIIII',reset,base,4,mask&0xffffffff,excluded));u.emu_start(reset,reset+2,count=1)
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x44a0d0,0x44a314,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x44a314
        sp=u.reg_read(UC_X86_REG_ESP);target=u.reg_read(UC_X86_REG_ESI);out=Selection()
        assert not fn(items,n+1,base,excluded,position,matrix,ai_class,player,mask,n+1,c.byref(out))
        expected=(target-heap)//1024+1 if target else absent
        assert out.selected==expected,(case,'selected',out.selected,expected)
        assert out.raised==((u.reg_read(UC_X86_REG_EDX)>>8)&255),(case,'raised')
        for i,off in enumerate([0x60,0x68,0x58]):assert struct.pack('<d',out.point[i])==bytes(u.mem_read(sp+off,8)),(case,'point',i)
        assert struct.pack('<d',out.distance)==bytes(u.mem_read(sp+0x70,8)),(case,'distance')
        selected+=target!=0;raised+=out.raised!=0
    return dict(result='PASS',cases=8192,selected=selected,raised=raised,scope='Original44a0d0 through44a314 without hooks. Ordered type/scene/AI filters, search point, closest selection, raised comparison and exclusion flag behavior. Stops before ray/effects; no gameplay proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
