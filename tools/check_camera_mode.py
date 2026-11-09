"""Compare original449c70(actor,-1,request) and real493a90; audio sink only hooked."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class State(c.Structure):
    _fields_=[('mode',c.c_int32),('request',c.c_int32),('selection',c.c_int32),('fixed_source',c.c_uint32),('euler',c.c_float*3),('desired_angle',c.c_float),('field1c4',c.c_float)]
class Controls(c.Structure):
    _fields_=[(x,c.c_uint8) for x in ['fixed','hold','special','alternative','gate','player','category','audio']]+[('angle',c.c_float),('field1c4',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);player=base;camera=base+4096;stack=base+32768;stop=base+60000
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    sounds=[]
    def audio(uc,address,size,context):
        sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<9I',uc.mem_read(sp,36))
        assert args[1:]==(6,0,0,100,0,0,0,0),args
        sounds.append(args[1:]);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,args[0])
    u.hook_add(UC_HOOK_CODE,audio,begin=0x48a630,end=0x48a630)
    fn=c.CDLL(str(library.resolve())).messiah_camera_mode_previous
    fn.argtypes=[c.POINTER(State),c.POINTER(Controls),c.c_int32,c.POINTER(c.c_uint8)]
    rng=random.Random(0x449c70);total=0
    for case in range(4096):
        state=State.from_buffer_copy(rng.randbytes(c.sizeof(State)))
        state.mode=rng.choice([-2147483648,-2,-1,0,1,2,5,2147483647]);before=bytes(state)
        flags=[int(rng.randrange(8)==0) for _ in range(4)]
        control=Controls(*flags,rng.randrange(2),rng.randrange(2),rng.choice([0,8,2,255]),rng.randrange(2),rng.uniform(-2000,2000),rng.uniform(-2000,2000))
        request=rng.randrange(-2147483648,2147483648);sound=c.c_uint8(99);sounds.clear()
        for at,val in [(0x4f89d0,state.mode),(0x715f0c,state.request),(0x4f74ec,state.selection)]:put(at,'i',val)
        put(0x7fddc8,'I',state.fixed_source);put(0x4fda4c,'I',camera);put(0x715398,'I',player if control.player else 0)
        put(player+0x18d,'B',control.category);put(0x4eab24,'I',control.audio)
        for at,val in zip([0x7fddb8,0x7fdd84,0x7fddb0,0x7fddb4,0x5d25e0],flags+[control.gate]):put(at,'B',val)
        u.mem_write(camera+0x94,before[16:28]);u.mem_write(camera+0x1b0,before[28:32]);u.mem_write(camera+0x1c4,before[32:36])
        u.mem_write(0x717c6c,bytes(control)[8:12]);u.mem_write(0x717c68,bytes(control)[12:16])
        put(stack,'IIii',stop,player,-1,request);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x449c70,stop,count=5000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert fn(c.byref(state),c.byref(control),request,c.byref(sound))==0
        expected=b''.join(bytes(u.mem_read(at,n)) for at,n in [(0x4f89d0,4),(0x715f0c,4),(0x4f74ec,4),(0x7fddc8,4),(camera+0x94,12),(camera+0x1b0,4),(camera+0x1c4,4)])
        assert bytes(state)==expected,case
        assert sound.value==len(sounds),case;total+=sound.value
    return dict(result='PASS',cases=4096,sounds=total,scope='Complete449c70 request -1 path and493a90, only audio48a630 replaced. Exact36 represented state bytes and sound6 arguments. Other449c70 requests excluded; no audio playback.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
