"""Compare camera property interpolation block with its original scalar helper."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Camera(c.Structure):
    _fields_=[('ground_clearance',c.c_float),('valid',c.c_uint32)]+[(n,c.c_float) for n in ('distance','angle','current_distance','current_angle','target_distance','target_angle','current_target_distance','current_target_angle')]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_camera_interpolate_properties;fn.argtypes=[c.POINTER(Camera),c.c_float]
    pair=lib.messiah_camera_pair;pair.argtypes=[c.POINTER(Camera),c.c_void_p,c.c_uint8,c.c_float,c.c_float]
    rng=random.Random(431240);offsets=[0x1a8,0x1b0,0x1a4,0x1ac,0x1b8,0x1c0,0x1b4,0x1bc]
    for case in range(4096):
        state=Camera(123,31,*[rng.uniform(-1e6,1e6) for _ in range(8)])
        speed=rng.choice([0.0,-0.0,float('nan'),float('inf'),-2.0,0.125,1.0,6.0]) if case%2==0 else rng.uniform(0.01,100)
        before=bytearray([0xa5]*0x200);before[0x1a0:0x1a4]=struct.pack('<f',speed)
        for (name,_),offset in zip(Camera._fields_[2:],offsets):before[offset:offset+4]=struct.pack('<f',getattr(state,name))
        u.mem_write(base,bytes(before));u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4befff,0x4bf09f,count=500);assert u.reg_read(UC_X86_REG_EIP)==0x4bf09f
        assert fn(c.byref(state),speed)==0
        expected=bytearray(before)
        for (name,_),offset in zip(Camera._fields_[2:],offsets):expected[offset:offset+4]=struct.pack('<f',getattr(state,name))
        assert bytes(u.mem_read(base,len(before)))==expected,case
        assert state.ground_clearance==123 and state.valid==31
    # Actual existing type15/16 state mutators, then the new update stage.
    state=Camera(123,31,0,0,0,0,0,0,0,0)
    controls=c.create_string_buffer(struct.pack('<B3xIf',1,0,0))
    assert pair(c.byref(state),controls,15,80,40)==0
    assert pair(c.byref(state),controls,16,160,24)==0
    assert fn(c.byref(state),1)==0
    assert (state.current_distance,state.current_angle,state.current_target_distance,state.current_target_angle)==(10,5,20,3)
    state.valid=2;before=bytes(state);assert fn(c.byref(state),1)==-1 and bytes(state)==before
    assert fn(None,1)==-1
    return dict(result='PASS',cases=4096,scope='Original4befff..4bf09f and real43ec40 without hooks. Whole512 camera bytes match; finite property values, zero/negative/NaN/infinite divisors. Existing script-pair mutators feed new stage. Branch selection, camera motion and collision not implemented by this stage.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
