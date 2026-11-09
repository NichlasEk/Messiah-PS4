"""Compare original43f956 spherical trigger gate with native finite-input math."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;trigger=actor+4096;stack=actor+32768
    u.mem_map(actor,65536);u.mem_write(actor+60000,b'\xdb\xe3')
    def stop(uc,address,size,data):
        if address in (0x43f8d0,0x43f9c4):uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,stop)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_sphere_test
    vector=c.c_float*3
    fn.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_uint16,c.POINTER(c.c_float),c.c_float,c.c_uint8,c.POINTER(c.c_uint8)]
    rng=random.Random(35);hits=0
    def f32(x):return struct.unpack('<f',struct.pack('<f',x))[0]
    for case in range(8192):
        position=[f32(rng.uniform(-10000,10000)) for _ in range(3)]
        center=[f32(rng.uniform(-10000,10000)) for _ in range(3)]
        offset=[f32(rng.uniform(-100,100)) for _ in range(3)]
        radius=rng.randrange(65536);tr=f32(rng.uniform(-65536,65536));enabled=(0,1,255)[case%3]
        if case%4==0:
            radius=0;tr=f32(rng.randrange(1,65536));center=[0,0,0];offset=[0,0,0]
            bits=struct.unpack('<I',struct.pack('<f',tr))[0]+(-1,0,1)[(case//4)%3]
            position=[struct.unpack('<f',struct.pack('<I',bits))[0],0,0];enabled=1
        if case%17==0:tr=rng.choice([float('nan'),float('inf'),-float('inf')])
        u.mem_write(actor+0x18,struct.pack('<3f',*position));u.mem_write(actor+0x1a0,struct.pack('<3f',*offset))
        u.mem_write(actor+0x19c,struct.pack('<H',radius));u.mem_write(trigger+0xc,struct.pack('<3f',*center))
        u.mem_write(trigger+0x24,struct.pack('<f',tr));u.mem_write(stack+0xb8,bytes([enabled]))
        u.emu_start(actor+60000,actor+60002,count=1)
        u.reg_write(UC_X86_REG_EBP,actor);u.reg_write(UC_X86_REG_ESI,trigger);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43f956,0x43f9c5,count=1000)
        pc=u.reg_read(UC_X86_REG_EIP);assert pc in (0x43f8d0,0x43f9c4)
        expected=pc==0x43f9c4;actual=c.c_uint8(77)
        assert not fn(vector(*position),vector(*offset),radius,vector(*center),tr,enabled,c.byref(actual))
        assert actual.value==expected,(case,actual.value,expected)
        hits+=expected
    return dict(result='PASS',cases=8192,hits=hits,scope='Original43f956..43f9c4 distance gate, finite coordinates, nonfinite radii, strict boundary and adjacent float values, signed trigger radius, bypass flag. Code hook only stops at branch destinations. No trigger effects or scene traversal proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
