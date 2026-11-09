"""Compare original camera motion branch selection and vector smoothing."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Motion(c.Structure):
    _fields_=[('position',c.c_float*3),('target',c.c_float*3)]
class Controls(c.Structure):
    _fields_=[(n,c.c_uint32) for n in ('interpolate','fixed_source','special_mode','special_flags','fixed_smoothing','actor_present','actor_flags')]+[('threshold_scale',c.c_float),('threshold_time',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768;actor=base+4096
    fn=c.CDLL(str(library.resolve())).messiah_camera_motion_step
    fn.argtypes=[c.POINTER(Motion),c.c_void_p,c.c_void_p,c.c_void_p,c.POINTER(Controls),c.POINTER(c.c_uint8)]
    rng=random.Random(4_000_000);counts=[0,0];divisors={}
    for case in range(8192):
        mode=case%8
        controls=Controls(0 if mode==0 else 1,mode==1,mode==2,1,mode==3,mode>=6,0x20000 if mode==7 else 0,rng.uniform(1,20),rng.uniform(1,10))
        position=[rng.uniform(-1000,1000) for _ in range(3)];target=[rng.uniform(-1000,1000) for _ in range(3)]
        desired=[p+rng.uniform(-200,200) for p in position];goal=[rng.uniform(-1000,1000) for _ in range(3)]
        reference=[p+rng.uniform(-50,50) for p in position]
        if case%17==0:reference=position[:];controls.threshold_scale=0
        if case%19==0:desired=position[:]
        state=Motion((c.c_float*3)(*position),(c.c_float*3)(*target))
        dp=struct.pack('<3f',*desired);dt=struct.pack('<3f',*goal);rp=struct.pack('<3f',*reference)
        before=bytearray([0xa5]*0x200);before[0x40:0x4c]=bytes(state.position);before[0x64:0x70]=bytes(state.target);before[0x70:0x7c]=dt;before[0x34:0x40]=rp
        u.mem_write(base,bytes(before));u.mem_write(stack+0x38,dp)
        for address,value in [(0x4f89d8,controls.interpolate),(0x7fddb0,controls.special_mode),(0x7fddb8,controls.fixed_smoothing)]:u.mem_write(address,bytes([value]))
        for address,value in [(0x7fddc8,actor if controls.fixed_source else 0),(0x7fdd5c,controls.special_flags),(0x715398,actor if controls.actor_present else 0),(actor+8,controls.actor_flags)]:u.mem_write(address,struct.pack('<I',value))
        u.mem_write(0x5b1968,struct.pack('<f',controls.threshold_scale));u.mem_write(0x5b1934,struct.pack('<f',controls.threshold_time))
        u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4bedff,0x4befa6,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x4befa6
        snapped=c.c_uint8(77)
        assert fn(c.byref(state),c.create_string_buffer(dp),c.create_string_buffer(dt),c.create_string_buffer(rp),c.byref(controls),c.byref(snapped))==0
        expected=bytearray(before);expected[0x40:0x4c]=bytes(state.position);expected[0x64:0x70]=bytes(state.target)
        actual=bytes(u.mem_read(base,len(before)))
        assert actual==expected,(case,struct.unpack('<3f',actual[0x40:0x4c]),list(state.position))
        assert snapped.value==u.mem_read(stack+0x9c,1)[0]
        counts[snapped.value]+=1
        if not snapped.value:
            divisor=struct.unpack('<f',u.mem_read(stack+8,4))[0]
            key=str(divisor) if divisor in (5,6,9,13) else 'adaptive';divisors[key]=divisors.get(key,0)+1
    before=bytes(state);snapped=c.c_uint8(77)
    assert fn(c.byref(state),None,None,None,c.byref(controls),c.byref(snapped))==-1 and bytes(state)==before and snapped.value==77
    return dict(result='PASS',cases=8192,smooth_snap_counts=counts,divisors=divisors,scope='Original4bedff..4befa6 with real43ec70; no hooks. Entire512 camera bytes and snap flag exact. Supplied post-collision desired position/reference/target and controls; no collision, target selection or complete camera update.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
