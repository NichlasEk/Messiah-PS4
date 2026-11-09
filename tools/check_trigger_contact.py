"""Compare supported native contact branches through original43f720."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Actor(c.Structure):
    _fields_=[(n,c.c_float*3) for n in ('position','previous','offset','facing','normal')]+[('core',c.c_uint32),('flags',c.c_uint32),('radius',c.c_uint16),('player',c.c_uint8)]
class Contact(c.Structure):
    _fields_=[('position',c.c_float*3),('direction',c.c_float*3),('radius',c.c_float),('planes',(c.c_float*4)*5),('flags',c.c_uint16),('state',c.c_uint16),('has_planes',c.c_uint8),('animation',c.c_uint8),('message',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;trigger=actor+4096;geometry=actor+8192;mesh=actor+12288;animation=actor+16384;stack=actor+32768;stop=actor+60000
    u.mem_map(actor,65536);u.mem_write(stop+16,b'\xdb\xe3')
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,value):u.mem_write(a,struct.pack('<I',value))
    def hook(uc,address,size,data):
        if address==0x4248f0: # Diagnostic print only.
            sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_contact;fn.argtypes=[c.POINTER(Actor),c.POINTER(Contact),c.c_uint8,c.POINTER(c.c_uint8)]
    rng=random.Random(43720);hits=0
    for case in range(8192):
        a=Actor();t=Contact();a.core=rng.getrandbits(32);a.flags=rng.getrandbits(32);a.player=case%2;a.radius=rng.randrange(10)
        for name in ('position','previous','offset','facing','normal'):
            getattr(a,name)[:]=[rng.uniform(-2,2) for _ in range(3)]
        for name in ('position','direction'):getattr(t,name)[:]=[rng.uniform(-2,2) for _ in range(3)]
        t.radius=rng.choice([0,1,5,-5,float('nan')]);t.flags=rng.choice([0,8,0x10,0x18,0x20])|rng.choice([0,0x800,0x1000,0x4000,0x5800])|rng.choice([0,0x200,0x400,0x600,0x2000])
        t.state=rng.getrandbits(16);t.has_planes=case%3!=0;t.animation=case%3==0
        planes=[[1,0,0,0],[0,1,0,-2],[0,-1,0,-2],[0,0,1,-2],[0,0,-1,-2]]
        for i,p in enumerate(planes):t.planes[i][:]=p
        if case%7==0:
            a.position[:]=[0,0,0];a.previous[:]=[1,0,0];a.offset[:]=[0,0,0];t.position[:]=[0,0,0];a.radius=1;t.radius=1
            a.facing[:]=[rng.choice([0.79,0.8,0.81]),0,0];t.direction[:]=[1,0,0]
        for offset,name in ((0x18,'position'),(0x3c,'previous'),(0x1a0,'offset'),(0x6c,'normal')):u.mem_write(actor+offset,bytes(getattr(a,name)))
        for offset,value in zip((0x80,0x8c,0x98),a.facing):u.mem_write(actor+offset,struct.pack('<f',value))
        put(actor+8,a.core);put(actor+0x188,a.flags);u.mem_write(actor+0x19c,struct.pack('<H',a.radius))
        put(0x715398,actor if a.player else 0)
        u.mem_write(trigger+0xc,bytes(t.position));u.mem_write(trigger+0x18,bytes(t.direction))
        put(trigger+0x24,geometry if t.has_planes else 0) if t.flags&0x20 else u.mem_write(trigger+0x24,struct.pack('<f',t.radius))
        u.mem_write(geometry+0x3c,bytes(t.planes));u.mem_write(trigger+0x28,struct.pack('<HH',t.state,t.flags))
        put(trigger+0x38,mesh);put(mesh+0xe4,animation);u.mem_write(animation,bytes([t.animation]));put(trigger+0x3c,0)
        distance=case%3!=0;u.mem_write(stack,struct.pack('<IIII',stop,trigger,actor,distance))
        u.emu_start(stop+16,stop+18,count=1);u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x43f720,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        hit=c.c_uint8(77);assert not fn(c.byref(a),c.byref(t),distance,c.byref(hit))
        assert hit.value==(u.reg_read(UC_X86_REG_EAX)&255),(case,'hit')
        assert a.core==read(actor+8) and a.flags==read(actor+0x188),(case,'actor')
        assert bytes(a.normal)==bytes(u.mem_read(actor+0x6c,12)),(case,'normal')
        assert (t.state,t.flags)==struct.unpack('<HH',u.mem_read(trigger+0x28,4)),(case,'trigger')
        hits+=hit.value
    return dict(result='PASS',cases=8192,hits=hits,scope='Complete original43f720 for plane, flag8/10 and no-effect branches; only diagnostic print hook. Includes linked-animation suppression, flag priority, empty message and geometry misses. Interaction/camera/message payload branches remain unsupported.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
