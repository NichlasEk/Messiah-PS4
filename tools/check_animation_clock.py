"""Check local animation-clock fields against original4484cc..44873f."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_action_animations import Group
class Clock(c.Structure):
    _fields_=[('phase',c.c_uint32),('state',c.c_uint32),('core_flags',c.c_uint32),('events',c.c_uint16)]
class Effect(c.Structure):
    _fields_=[('ended',c.c_uint8),('release_constraint',c.c_uint8),('rotation_degrees',c.c_int16)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EDI,UC_X86_REG_EAX,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);actor=base;group=base+4096;anim=base+8192;action=base+12288;constraint=base+16384;child=base+20480;stack=base+32768
    def put(at,fmt,*v):u.mem_write(at,struct.pack('<'+fmt,*v))
    def get(at,fmt):return struct.unpack('<'+fmt,u.mem_read(at,struct.calcsize('<'+fmt)))
    put(actor+0x160,'II',action,group);put(group,'I',anim);put(action+44,'I',constraint);put(constraint+32,'I',child)
    lib=c.CDLL(str(library.resolve()));lib.messiah_animation_clock_step.argtypes=[c.POINTER(Clock),c.POINTER(Group),c.c_void_p,c.POINTER(Effect)]
    rng=random.Random(0x4484cc);ends=skips=releases=0
    for case in range(8192):
        duration=rng.choice([0,1,2,51,32767,32768,65535,rng.randrange(65536)])
        speed=rng.choice([0,52428,65536,0xffffffff,rng.getrandbits(32)])
        phase=rng.choice([0,(duration<<16)-1,(duration<<16),0x7fffffff,0x80000000,rng.getrandbits(32)])&0xffffffff
        state=rng.getrandbits(32);core=rng.getrandbits(32);events=rng.randrange(65536);start=rng.randrange(256)
        mask=rng.choice([0,0x8000000,0xffffffff,rng.getrandbits(32)])
        put(actor+8,'I',core);put(actor+0x168,'I',phase);put(actor+0x180,'H',events);put(actor+0x188,'I',state)
        put(group+5,'B',start);put(group+8,'I',speed);put(anim,'H',duration);put(action+28,'I',mask);put(child+0x188,'I',0x200)
        u.reg_write(UC_X86_REG_EBP,actor);u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EDI,anim);u.reg_write(UC_X86_REG_EAX,state)
        u.emu_start(0x4484cc,0x44873f,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x44873f
        g=Group();g.sequence.field0=duration;g.speed=speed;g.range_start=start
        record=bytearray(52);struct.pack_into('<I',record,28,mask);buf=c.create_string_buffer(bytes(record))
        clock=Clock(phase,state,core,events);effect=Effect()
        assert not lib.messiah_animation_clock_step(c.byref(clock),c.byref(g),buf,c.byref(effect))
        original=(get(actor+0x168,'I')[0],get(actor+0x188,'I')[0],get(actor+8,'I')[0],get(actor+0x180,'H')[0])
        assert original==(clock.phase,clock.state,clock.core_flags,clock.events),(case,original,clock.phase,clock.state,clock.core_flags,clock.events)
        assert bool(effect.release_constraint)==(get(child+0x188,'I')[0]==0)
        assert not effect.rotation_degrees
        ends+=effect.ended;skips+=bool(state&0x10000);releases+=effect.release_constraint
    # Full function entry/return, absent group: no hooks and no action pointer.
    # Poison all actor bytes to detect changes beyond the four modeled fields.
    stop=stack+4096
    for case in range(1024):
        actor_bytes=bytearray(rng.randbytes(0x274))
        struct.pack_into('<II',actor_bytes,0x160,0,0)
        u.mem_write(actor,bytes(actor_bytes));put(stack,'II',stop,actor)
        u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x447db0,stop,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert bytes(u.mem_read(actor,len(actor_bytes)))==actor_bytes
        phase,=struct.unpack_from('<I',actor_bytes,0x168)
        state,=struct.unpack_from('<I',actor_bytes,0x188)
        core,=struct.unpack_from('<I',actor_bytes,8)
        events,=struct.unpack_from('<H',actor_bytes,0x180)
        clock=Clock(phase,state,core,events);before=bytes(clock);effect=Effect(1,1,123)
        assert not lib.messiah_animation_clock_step(c.byref(clock),None,None,c.byref(effect))
        assert bytes(clock)==before and not any(bytes(effect))
    return dict(result='PASS',cases=8192,null_group_cases=1024,ends=ends,skipped_increments=skips,constraint_releases=releases,scope='Full447db0 no-group return plus original4484cc..44873f nonempty clock segment, no hooks, including direct constraint child and one-frame tail. Rotation zero; nonzero rotation is emitted but matrix application and null-constraint global search are not covered. No scheduler or wall-clock cadence proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
