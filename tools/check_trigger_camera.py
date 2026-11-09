"""Compare original43f720 camera trigger branch and shared saved state."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_trigger_pass import Node,Pass
class Controls(c.Structure):
    _fields_=[('override',c.c_uint32),('transition',c.c_uint8),('locked',c.c_uint8),('scene_count',c.c_uint16)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;trigger=actor+4096;camera=actor+8192;scene=actor+12288;descriptor=actor+16384;stack=actor+32768;stop=actor+60000
    u.mem_map(actor,65536);u.mem_write(stop+16,b'\xdb\xe3')
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,value):u.mem_write(a,struct.pack('<I',value))
    def hook(uc,address,size,data):
        if address==0x4248f0:
            sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_camera_enter
    fn.argtypes=[c.POINTER(Node),c.c_size_t,c.c_size_t,c.POINTER(Pass),c.POINTER(Controls),c.c_int16,c.c_int16]
    rng=random.Random(43);absent=c.c_size_t(-1).value
    for case in range(4096):
        nodes=(Node*2)();state=Pass(0,rng.choice([0,1,2,3]),rng.choice([0,1,absent]),0,0)
        floats=[0.0,-1.5,65535.0,-32768.5,float('inf'),float('-inf'),float('nan'),rng.uniform(-1e10,1e10)]
        state.distance=rng.choice(floats);state.height=rng.choice(floats)
        controls=Controls(rng.choice([0,0,1]),rng.choice([0,0,1]),rng.choice([0,0,1]),0)
        for i in range(2):
            nodes[i]=Node(absent,0,0x40,rng.randrange(-32768,32768),rng.randrange(65536))
            u.mem_write(trigger+i*68+48,struct.pack('<hH',nodes[i].distance,nodes[i].height))
        distance=rng.choice([0,-32768,32767,rng.randrange(-32768,32768)])
        height=rng.choice([0,-32768,32767,rng.randrange(-32768,32768)])
        u.mem_write(actor+0x180,struct.pack('<H',state.header_flags));u.mem_write(actor+0x19c,struct.pack('<H',1));put(actor+0x234,scene);put(scene+0x1c,descriptor)
        put(trigger+0x24,0x3f800000);u.mem_write(trigger+0x2a,struct.pack('<Hhh',0x40,distance,height));put(trigger+0x38,0)
        put(0x715398,0);put(0x7fdd80,controls.override);u.mem_write(0x7fdd84,bytes([controls.transition]));u.mem_write(0x7fdda4,bytes([controls.locked]))
        put(0x5ce300,camera);put(0x5d2574,0 if state.camera_trigger==absent else trigger+state.camera_trigger*68)
        u.mem_write(camera+0x1b0,struct.pack('<f',state.distance));u.mem_write(camera+0x1a8,struct.pack('<f',state.height))
        u.mem_write(stack,struct.pack('<IIII',stop,trigger,actor,1));u.emu_start(stop+16,stop+18,count=1)
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x43f720,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(nodes,2,0,c.byref(state),c.byref(controls),distance,height)
        pointer=read(0x5d2574);assert state.camera_trigger==((pointer-trigger)//68 if pointer else absent)
        assert struct.pack('<f',state.distance)==bytes(u.mem_read(camera+0x1b0,4)),case
        assert struct.pack('<f',state.height)==bytes(u.mem_read(camera+0x1a8,4)),case
        for i in range(2):assert (nodes[i].distance,nodes[i].height)==struct.unpack('<hH',u.mem_read(trigger+i*68+48,4)),case
    return dict(result='PASS',cases=4096,scope='Full original43f720 camera branch with real geometry and only debug-print hook. Save-on-first-selection, signed requests, integer conversion including nonfinite camera values, independent gates. Scene path interpolation excluded.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
