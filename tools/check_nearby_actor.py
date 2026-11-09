"""Compare ordered nearby actor query with complete original44c4b0, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Actor(c.Structure):
    _fields_=[('position',c.c_float*3),('offset',c.c_float*3),('actor_flags',c.c_uint32),('header_class',c.c_uint32),('type',c.c_uint8),('rank',c.c_uint8)]
class State(c.Structure):
    _fields_=[('header_class',c.c_uint32),('type',c.c_uint32),('rank',c.c_uint32),('selected',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;observer=base+20000;stack=base+32768;stop=base+60000
    u.mem_map(base,65536);u.mem_write(stop+16,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_actor_nearby
    fn.argtypes=[c.POINTER(Actor),c.c_size_t,c.POINTER(c.c_float),c.c_int32,c.c_float,c.c_uint8,c.c_size_t,c.POINTER(State)]
    rng=random.Random(83);hits=0
    for case in range(8192):
        count=case%7;actors=(Actor*count)();origin=(c.c_float*3)(*[rng.uniform(-20,20) for _ in range(3)])
        radius=c.c_float(rng.choice([0,1,-1,10,100,rng.uniform(-100,100)])).value
        enabled=rng.choice([0,1,1,-1]);set_target=rng.choice([0,1,255]);initial=[rng.getrandbits(32) for _ in range(3)]
        # selected prior pointer is deliberately unrelated to the query list.
        state=State(*initial,9);u.mem_write(observer+0x23c,struct.pack('<I',base+9*2048))
        u.mem_write(observer+0x18,bytes(origin));u.mem_write(0x5d257c,struct.pack('<III',*initial))
        for i,a in enumerate(actors):
            a.position[:]=[rng.uniform(-50,50) for _ in range(3)];a.offset[:]=[rng.uniform(-10,10) for _ in range(3)]
            if case%11==0:a.position[:]=origin[:];a.offset[:]=[0,0,0]
            if case%13==0:a.position[:]=origin[:];a.offset[:]=[radius,0,0]
            a.actor_flags=rng.choice([0,0x100,0x101]);a.header_class=rng.getrandbits(32);a.type=rng.randrange(256);a.rank=rng.randrange(256)
            ptr=base+i*2048;header=ptr+1024
            u.mem_write(ptr+0x18,bytes(a.position));u.mem_write(ptr+0x54,bytes(a.offset))
            u.mem_write(ptr+0x194,struct.pack('<I',a.actor_flags));u.mem_write(ptr+0x18d,bytes([a.type,0,a.rank]))
            u.mem_write(ptr+0x14,struct.pack('<I',header));u.mem_write(header+0x104,struct.pack('<I',a.header_class))
            u.mem_write(ptr+0x270,struct.pack('<I',base+(i+1)*2048 if i+1<count else 0))
        u.mem_write(0x5d25b4,struct.pack('<I',base if count else 0))
        u.mem_write(stack,struct.pack('<IIifI',stop,observer,enabled,radius,set_target));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop+16,stop+18,count=1);u.emu_start(0x44c4b0,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=struct.unpack('<III',u.mem_read(0x5d257c,12));ptr=struct.unpack('<I',u.mem_read(observer+0x23c,4))[0]
        selected=(ptr-base)//2048 if ptr else c.c_size_t(-1).value
        assert not fn(actors,count,origin,enabled,radius,set_target,count,c.byref(state))
        assert (state.header_class,state.type,state.rank)==expected,(case,expected)
        assert state.selected==selected,(case,state.selected,selected)
        hits+=state.header_class!=initial[0] and bool(enabled)
    return dict(result='PASS',cases=8192,hits=hits,scope='Complete44c4b0 no hooks; ordered first hits, disabled/reset, retained globals and selection, offsets, negative radii, exact boundaries. No world scheduler proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
