"""Execute complete4492d0 actor-to-model animation binding without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_animation_transition import Playback
from check_action_animations import Group
class Binding(c.Structure):
    _fields_=[('first',c.POINTER(Group)),('second',c.POINTER(Group)),('packed_frame',c.c_uint32),('second_frame',c.c_uint32),('blend',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);actor=base;instance=base+4096;g1=base+8192;g2=base+12288;stack=base+32768;stop=stack+4096
    def put(at,fmt,*v):u.mem_write(at,struct.pack('<'+fmt,*v))
    def word(at):return struct.unpack('<I',u.mem_read(at,4))[0]
    put(actor+16,'I',instance);put(g1,'I',0x12345678);put(g2,'I',0x87654321)
    lib=c.CDLL(str(library.resolve()));lib.messiah_animation_pose_bind.argtypes=[c.POINTER(Playback),c.POINTER(Binding)]
    rng=random.Random(0x4492d0);a=Group();b=Group();expired=0
    for i in range(8192):
        first=i%3!=0;second=i%4!=0;left=0 if i%5==0 else rng.randrange(1,65536);total=rng.randrange(1,65536)
        phase=rng.getrandbits(32);frame=rng.randrange(65536);blend=rng.uniform(-3,3)
        put(actor+0x164,'II',g1 if first else 0,phase);put(actor+0x170,'HHH',left,total,frame);put(actor+0x178,'I',g2 if second else 0)
        put(instance+0x3c,'f',blend);put(stack,'II',stop,actor);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4492d0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        p=Playback();p.group=c.pointer(a) if first else None;p.previous_group=c.pointer(b) if second else None
        p.phase=phase;p.previous_frame=frame;p.blend_left=left;p.blend_total=total
        result=Binding();result.blend=blend
        assert not lib.messiah_animation_pose_bind(c.byref(p),c.byref(result))
        assert bool(result.first)==first and bool(result.second)==second
        assert word(instance+12)==(0x12345678 if first else 0) and word(instance+16)==(0x87654321 if second else 0)
        assert bytes(u.mem_read(instance+0x34,12))==struct.pack('<IIf',result.packed_frame,result.second_frame,result.blend)
        assert struct.unpack('<H',u.mem_read(actor+0x170,2))[0]==p.blend_left
        assert bool(word(actor+0x178))==bool(p.previous_group)
        expired+=bool(second and not left)
    return dict(result='PASS',cases=8192,expired_previous_groups=expired,scope='Complete original4492d0 no hooks; symbolic first/second resources, phase/previous row/blend bits, countdown and delayed removal. Zero blend denominator excluded; native rejects. No pose evaluation or scheduler proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
