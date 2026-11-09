"""Verify post-pose root motion against original46d793..46d87e and467020."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Motion(c.Structure):
    _fields_=[('delta',c.c_float*3),('position',c.c_float*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);instance=base;actor=base+4096;anim=base+8192;action=base+12288;matrix=base+16384;position=base+20480;stack=base+32768
    def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
    put(instance+12,'I',anim);put(instance+20,'I',actor);put(instance+72,'II',position,matrix);put(actor+0x160,'I',action)
    lib=c.CDLL(str(library.resolve()));lib.messiah_pose_root_motion.argtypes=[c.c_uint16,c.c_uint16,c.POINTER(c.c_int16),c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(Motion)]
    rng=random.Random(0x46d793);skips=0
    for i in range(8192):
        flags=rng.randrange(65536);header=rng.randrange(65536)
        motion=(c.c_int16*3)(*[rng.randrange(-32768,32768) for _ in range(3)])
        velocity=(c.c_float*3)(*[rng.uniform(-100,100) for _ in range(3)])
        orientation=(c.c_float*12)(*[rng.uniform(-10,10) for _ in range(12)])
        state=Motion((c.c_float*3)(*[rng.uniform(-100,100) for _ in range(3)]),(c.c_float*3)(*[rng.uniform(-1e5,1e5) for _ in range(3)]))
        put(anim+10,'H',flags);put(actor+0x186,'H',header)
        u.mem_write(action+14,bytes(motion));u.mem_write(actor+0x150,bytes(velocity));u.mem_write(matrix,bytes(orientation));u.mem_write(position,bytes(state.position));u.mem_write(instance+40,bytes(state.delta))
        u.reg_write(UC_X86_REG_EBP,instance);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46d793,0x46d87e,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x46d87e
        assert not lib.messiah_pose_root_motion(flags,header,motion,velocity,orientation,c.byref(state))
        assert bytes(state.delta)==bytes(u.mem_read(instance+40,12)),(i,'delta')
        assert bytes(state.position)==bytes(u.mem_read(position,12)),(i,'position')
        skips+=bool(header&0x4000)
    return dict(result='PASS',cases=8192,suppressed_positions=skips,scope='Original46d793..46d87e plus full467020 no hooks; flags/filtering, signed action tenths, extra velocity, rotated position and delta byte-exact. No outer model gate, gravity/collision or scheduler proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
