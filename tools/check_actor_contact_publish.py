"""Compare complete actor contact-angle publication461ed2..462095 without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Queries(c.Structure):
    _fields_=[('angle',c.c_int16),('face_angle',c.c_int16),('material_flags',c.c_uint32),('valid',c.c_uint32)]
class State(c.Structure):
    _fields_=[('queries',Queries),('normal',c.c_float*3),('previous_start',c.c_float*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBX,UC_X86_REG_EIP,UC_X86_REG_FPCW
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;stack=actor+32768;u.mem_map(actor,65536);u.reg_write(UC_X86_REG_FPCW,0x37f)
    def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_collision_publish_actor;v=c.POINTER(c.c_float)
    fn.argtypes=[c.c_uint32,v,v,v,v,c.POINTER(State)]
    rng=random.Random(0x461ed2);updates=0
    def vector(n,scale):return (c.c_float*n)(*[rng.uniform(-scale,scale) for _ in range(n)])
    for i in range(8192):
        flags=rng.getrandbits(32);orientation=vector(12,10);previous=vector(3,1e5);normal=vector(3,1);start=vector(3,1e5)
        state=State(Queries(rng.randrange(-32768,32768),rng.randrange(-32768,32768),rng.getrandbits(32),rng.getrandbits(32)),vector(3,10),vector(3,1e5))
        if i%7==0:normal[0]=normal[2]=0
        if i%11==0:orientation[2]=orientation[8]=0
        if i%13==0:previous=(c.c_float*3)(*state.previous_start)
        put(actor+8,'I',flags);u.mem_write(actor+0x78,bytes(orientation));u.mem_write(actor+0x30,bytes(previous))
        put(actor+0x1b8,'hh',state.queries.angle,state.queries.face_angle)
        u.mem_write(actor+0x1e8,bytes(state.previous_start));u.mem_write(actor+0x1f4,bytes(state.normal))
        u.mem_write(0x5b1994,bytes(normal));u.mem_write(0x5b1944,bytes(start))
        old_material=state.queries.material_flags;old_valid=state.queries.valid
        u.reg_write(UC_X86_REG_EBX,actor);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x461ed2,0x462095,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x462095
        assert not fn(flags,orientation,previous,normal,start,c.byref(state))
        assert struct.pack('<hh',state.queries.angle,state.queries.face_angle)==bytes(u.mem_read(actor+0x1b8,4)),(i,'angles')
        assert bytes(state.normal)==bytes(u.mem_read(actor+0x1f4,12)),(i,'normal')
        assert bytes(state.previous_start)==bytes(u.mem_read(actor+0x1e8,12)),(i,'start')
        assert state.queries.material_flags==old_material and state.queries.valid==(old_valid|3 if flags&0x180000 else old_valid)
        updates+=bool(flags&0x180000)
    old=bytes(state);normal[1]=float('nan')
    assert fn(0x80000,orientation,previous,normal,start,c.byref(state))==-1 and bytes(state)==old
    assert not fn(0,None,None,None,start,c.byref(state))
    return dict(result='PASS',cases=8192,angle_updates=updates,scope='Original461ed2..462095 with complete420090 and44df80, no hooks. Angles, retained normal, previous collision start byte-exact; material untouched. No cache, object mutation or4cd1e0 callback.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
