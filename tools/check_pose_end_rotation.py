"""Verify complete original end-rotation stage including420b80 and4670e0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EDX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);actor=base;action=base+4096;stack=base+32768
    lib=c.CDLL(str(library.resolve()));lib.messiah_pose_end_rotation.argtypes=[c.c_int16,c.POINTER(c.c_float),c.POINTER(c.c_float)]
    rng=random.Random(0x4485ef);cases=0
    angles=[0,1,-1,90,-90,180,-180,32767,-32768]+[rng.randrange(-32768,32768) for _ in range(4096)]
    for angle in angles:
        orientation=(c.c_float*12)(*[rng.uniform(-1000,1000) for _ in range(12)])
        rotation=(c.c_float*12)(*[rng.uniform(-100,100) for _ in range(12)])
        u.mem_write(actor+0x78,bytes(orientation));u.mem_write(actor+0xd8,bytes(rotation));u.mem_write(action+12,struct.pack('<h',angle))
        u.reg_write(UC_X86_REG_EBP,actor);u.reg_write(UC_X86_REG_EDX,action);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4485ef,0x4486d7,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4486d7
        assert not lib.messiah_pose_end_rotation(angle,orientation,rotation)
        assert bytes(orientation)==bytes(u.mem_read(actor+0x78,48)),(angle,'orientation')
        assert bytes(rotation)==bytes(u.mem_read(actor+0xd8,48)),(angle,'rotation')
        cases+=1
    return dict(result='PASS',cases=cases,scope='Original4485ef..4486d7 with full420b80 and4670e0, no hooks. Signed-degree extremes, zero no-op, arbitrary finite matrices including translations; orientation and last rotation byte-exact on host. No world movement/constraint release or PS4 libm runtime claim.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
