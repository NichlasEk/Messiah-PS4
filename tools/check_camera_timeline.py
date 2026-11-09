"""Compare special camera timeline with original, stubbing diagnostic print only."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Motion(c.Structure):
    _fields_=[('position',c.c_float*3),('target',c.c_float*3)]
class Timeline(c.Structure):
    _fields_=[('time',c.c_float),('previous',c.c_float),('end',c.c_float),('step',c.c_float),('flags',c.c_uint32),('active',c.c_uint32),('saved',Motion)]
class Tracks(c.Structure):
    _fields_=[('position_keys',c.c_void_p),('target_keys',c.c_void_p),('position_count',c.c_size_t),('target_count',c.c_size_t),('fixed',Motion)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);camera=base;record=base+4096;keys_ptr=base+8192;stack=base+32768
    def diagnostic(uc,address,size,data):
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,diagnostic,begin=0x4248f0,end=0x4248f0)
    fn=c.CDLL(str(library.resolve())).messiah_camera_timeline_step
    fn.argtypes=[c.POINTER(Timeline),c.POINTER(Tracks),c.POINTER(Motion),c.POINTER(Motion)]
    rng=random.Random(0x4c0648)
    for case in range(4096):
        def motion():return Motion.from_buffer_copy(struct.pack('<6f',*(rng.uniform(-1000,1000) for _ in range(6))))
        current=motion();desired=motion();fixed=motion();saved=motion()
        t=[-1,0,5,10,11,rng.uniform(-10,20)][case%6]
        state=Timeline(t,-5,10,rng.uniform(-2,2),case%4,1,saved)
        keys=b''.join(struct.pack('<i11f',time,0.2,0.4,*(rng.uniform(-1000,1000) for _ in range(9))) for time in [0,10])
        key_buffer=c.create_string_buffer(keys);pc=2 if case%3 else 0;tc=2 if case%5 else 0
        tracks=Tracks(c.addressof(key_buffer),c.addressof(key_buffer),pc,tc,fixed);absent=case%17==0
        u.mem_write(keys_ptr,keys);u.mem_write(record+0x10,struct.pack('<II',pc,keys_ptr));u.mem_write(record+0x30,struct.pack('<II',tc,keys_ptr))
        u.mem_write(record+0x24,bytes(fixed)[:12]);u.mem_write(record+0x44,bytes(fixed)[12:])
        for offset,data in [(0x40,bytes(current)[:12]),(0x64,bytes(current)[12:]),(0x4c,bytes(desired)[:12]),(0x70,bytes(desired)[12:])]:u.mem_write(camera+offset,data)
        for address,data in [(0x7fddb0,b'\x01'),(0x7fdd7c,struct.pack('<I',0 if absent else record)),(0x7fdd4c,struct.pack('<f',state.time)),(0x7fdd50,struct.pack('<f',state.previous)),(0x7fdd58,struct.pack('<f',state.end)),(0x7fdd48,struct.pack('<f',state.step)),(0x7fdd5c,struct.pack('<I',state.flags)),(0x7fdd60,bytes(saved))]:u.mem_write(address,data)
        u.reg_write(UC_X86_REG_EBP,camera);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4c0648,0x4bfbd5,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4bfbd5
        assert fn(c.byref(state),None if absent else c.byref(tracks),c.byref(current),c.byref(desired))==0
        assert bytes(current)==bytes(u.mem_read(camera+0x40,12))+bytes(u.mem_read(camera+0x64,12)),('current',case)
        assert bytes(desired)==bytes(u.mem_read(camera+0x4c,12))+bytes(u.mem_read(camera+0x70,12)),('desired',case)
        assert struct.pack('<2f',state.time,state.previous)==bytes(u.mem_read(0x7fdd4c,8)),('time',case)
        assert state.active==u.mem_read(0x7fddb0,1)[0],('active',case)
    return dict(result='PASS',cases=4096,scope='Original4c0648..4bfbd5; diagnostic4248f0 only stubbed. Real key evaluator. Exact current/desired vectors,time/previous time,active flag. Static/keyed tracks, absent record, expiry flags and time=end boundary.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
