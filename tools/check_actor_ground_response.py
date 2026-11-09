"""Compare original ground response; only fallback collision call is scripted."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Contact(c.Structure):
    _fields_=[('fraction',c.c_float),('normal_y',c.c_float),('position',c.c_float*3),('flags',c.c_uint32)]
class Ray(c.Structure):
    _fields_=[('position',c.c_float*3),('flags',c.c_uint32)]
class Motion(c.Structure):
    _fields_=[('flags',c.c_uint32),('state',c.c_uint32),('distance',c.c_int16),('velocity',c.c_float*3),('position',c.c_float*3),('plane',c.c_float*4)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;action=actor+4096;model=actor+8192;plane=actor+12288;stack=actor+32768;u.mem_map(actor,65536)
    def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
    put(actor+16,'I',model);put(model+0x7c,'I',plane);put(actor+0x160,'I',action)
    ray=Ray();calls=[]
    def hook(uc,address,size,user):
        sp=uc.reg_read(UC_X86_REG_ESP);ret,out=struct.unpack('<II',uc.mem_read(sp,8))
        uc.mem_write(out,bytes(ray.position));calls.append(1)
        flags_ptr=struct.unpack('<I',uc.mem_read(sp+0x20,4))[0]
        uc.mem_write(flags_ptr,struct.pack('<I',ray.flags))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=0x42b0d0,end=0x42b0d0)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_ground_response
    fn.argtypes=[c.c_uint8,c.c_float,c.c_float,c.c_uint16,c.c_float,c.POINTER(Contact),c.POINTER(Ray),c.POINTER(Motion)]
    rng=random.Random(0x448bed);rays=grounded=0
    def vector(n,scale):return (c.c_float*n)(*[rng.uniform(-scale,scale) for _ in range(n)])
    for i in range(8192):
        flags=rng.randrange(256);gravity=c.c_float(rng.uniform(-10,10)).value;terminal=c.c_float(rng.uniform(-100,100)).value
        radius=rng.randrange(1,65536);offset=c.c_float(rng.uniform(-10000,10000)).value
        contact=Contact(rng.choice([0,.11,.22,1,rng.random()]),rng.choice([0,.7,1,rng.uniform(-1,1)]),vector(3,1e5),rng.choice([0,1,0x4000000]))
        state=Motion(rng.randrange(2**32),rng.randrange(2**32),0,vector(3,100),vector(3,1e5),vector(4,100))
        ray=Ray(vector(3,1e5),rng.choice([0,1,0x4000000]));calls.clear()
        put(actor+8,'I',state.flags);put(actor+0x188,'I',state.state);put(actor+0x176,'h',state.distance)
        u.mem_write(actor+0x13c,bytes(state.velocity));u.mem_write(actor+0x18,bytes(state.position));u.mem_write(plane,bytes(state.plane))
        put(actor+0x148,'ff',gravity,terminal);put(actor+0x19e,'H',radius);put(actor+0x1b0,'f',offset)
        put(actor+0x164,'I',rng.choice([0,action]));put(action+3,'B',flags)
        put(stack+0x30,'I',contact.flags);u.mem_write(stack+0x40,bytes(contact.position));u.mem_write(stack+0x34,bytes(vector(3,1e5)))
        put(0x5b1934,'f',contact.fraction);put(0x5b1998,'f',contact.normal_y)
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,actor)
        u.emu_start(0x448bed,0x448e36,count=3000);assert u.reg_read(UC_X86_REG_EIP)==0x448e36
        before=bytes(state)
        if calls:
            assert fn(flags,gravity,terminal,radius,offset,c.byref(contact),None,c.byref(state))==-4
            assert bytes(state)==before
        assert not fn(flags,gravity,terminal,radius,offset,c.byref(contact),c.byref(ray),c.byref(state))
        for name,addr,n in [('velocity',actor+0x13c,12),('position',actor+0x18,12),('plane',plane,16)]:
            assert bytes(getattr(state,name))==bytes(u.mem_read(addr,n)),(i,name,list(getattr(state,name)),struct.unpack('<'+str(n//4)+'f',u.mem_read(addr,n)))
        assert state.flags==struct.unpack('<I',u.mem_read(actor+8,4))[0],(i,'flags')
        assert state.state==struct.unpack('<I',u.mem_read(actor+0x188,4))[0],(i,'state')
        assert state.distance==struct.unpack('<h',u.mem_read(actor+0x176,2))[0],(i,'distance')
        rays+=bool(calls);grounded+=bool((state.flags&0x80000) and not (struct.unpack('<I',before[:4])[0]&0x80000))
    return dict(result='PASS',cases=8192,fallback_rays=rays,new_ground_flags=grounded,scope='Original448bed..448e36 including449xxx response branches; fallback42b0d0 alone stubbed with supplied ray result. Native flags/state/distance/velocity/position/model plane exact. No query traversal, damping or dynamic platform correction.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
