"""Compare original43f74c plane trigger gate with native finite-input math."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;trigger=actor+4096;stack=actor+32768
    u.mem_map(actor,65536);u.mem_write(actor+60000,b'\xdb\xe3')
    def stop(uc,address,size,data):
        if address in (0x43f8d0,0x43f891):uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,stop)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_plane_test
    vector=c.c_float*3;plane_array=(c.c_float*4)*5
    fn.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float*4),c.POINTER(c.c_uint8)]
    rng=random.Random(350);hits=0
    def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
    for case in range(8192):
        position=[f32(rng.uniform(-100,100)) for _ in range(3)]
        previous=[f32(rng.uniform(-100,100)) for _ in range(3)]
        planes=[[f32(rng.uniform(-2,2)) for _ in range(4)] for _ in range(5)]
        if case%2==0:
            planes=[[1,0,0,0],[0,1,0,-1],[0,-1,0,-1],[0,0,1,-1],[0,0,-1,-1]]
            position=[rng.choice([-1,0,1]),rng.choice([-1,0,1]),rng.choice([-1,0,1])]
            previous=[rng.choice([-1,0,1]),0,0]
        if case%8==0:
            position=[0,0,0];previous=[1,0,0]
            side=(case//8)%4+1
            planes[side][3]=rng.choice([-1,0,1])*f32(2**-120)
        u.mem_write(actor+0x18,struct.pack('<3f',*position));u.mem_write(actor+0x3c,struct.pack('<3f',*previous))
        u.mem_write(trigger+0x3c,struct.pack('<20f',*(v for p in planes for v in p)))
        u.emu_start(actor+60000,actor+60002,count=1)
        u.reg_write(UC_X86_REG_EBP,actor);u.reg_write(UC_X86_REG_EBX,trigger);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43f74c,0x43f892,count=1000)
        pc=u.reg_read(UC_X86_REG_EIP);assert pc in (0x43f8d0,0x43f891)
        expected=pc==0x43f891;actual=c.c_uint8(77)
        assert not fn(vector(*position),vector(*previous),plane_array(*( (c.c_float*4)(*p) for p in planes)),c.byref(actual))
        assert actual.value==expected,(case,actual.value,expected)
        hits+=expected
    return dict(result='PASS',cases=8192,hits=hits,scope='Original43f74c..43f891 plane geometry gate, finite inputs and exact front/previous/side boundaries. Stops before trigger effects. No scene traversal or plane construction proof.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
