"""Compare complete original448a20 for actor type bit20, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Motion(c.Structure):
    _fields_=[('flags',c.c_uint32),('velocity',c.c_float*3),('position',c.c_float*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;action=actor+4096;stack=actor+32768;stop=actor+61440;u.mem_map(actor,65536)
    lib=c.CDLL(str(library.resolve()));lib.messiah_actor_type20_motion.argtypes=[c.c_uint8,c.c_uint8,c.c_float,c.c_float,c.POINTER(Motion)]
    rng=random.Random(0x448a20);skips=changes=0
    for i in range(8192):
        state=Motion(rng.randrange(2**32),(c.c_float*3)(*[rng.uniform(-100,100) for _ in range(3)]),(c.c_float*3)(*[rng.uniform(-1e5,1e5) for _ in range(3)]))
        kind=rng.randrange(256)|0x20;flags=rng.randrange(256)
        gravity=c.c_float(0 if i%17==0 else rng.uniform(-10,10)).value
        terminal=c.c_float(state.velocity[1] if i%11==0 else rng.uniform(-100,100)).value
        data=bytearray(rng.randbytes(0x280))
        struct.pack_into('<I',data,8,state.flags);data[0x18d]=kind
        data[0x18:0x24]=bytes(state.position);data[0x13c:0x148]=bytes(state.velocity)
        struct.pack_into('<ff',data,0x148,gravity,terminal);struct.pack_into('<I',data,0x160,action)
        u.mem_write(actor,bytes(data));u.mem_write(action+3,bytes([flags]))
        u.mem_write(stack,struct.pack('<II',stop,actor));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x448a20,stop,count=2000);assert u.reg_read(UC_X86_REG_EIP)==stop
        old=bytes(state.velocity)
        assert not lib.messiah_actor_type20_motion(kind,flags,gravity,terminal,c.byref(state))
        data[8:12]=struct.pack('<I',state.flags);data[0x18:0x24]=bytes(state.position);data[0x13c:0x148]=bytes(state.velocity)
        assert bytes(u.mem_read(actor,len(data)))==bytes(data),i
        skips+=bool(flags&0x20);changes+=old!=bytes(state.velocity)
    before=bytes(state)
    assert lib.messiah_actor_type20_motion(0,0,0,0,c.byref(state))==-1 and bytes(state)==before
    assert lib.messiah_actor_type20_motion(0x20,0,float('nan'),0,c.byref(state))==-1 and bytes(state)==before
    return dict(result='PASS',cases=8192,action_skips=skips,velocity_changes=changes,scope='Complete448a20 type-bit20 branch no hooks; compares entire actor bytes after native flags/velocity/position mapping. No ground actor branch, collision or game tick.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
