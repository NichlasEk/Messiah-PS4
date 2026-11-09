"""Compare skeleton matrix primitives with complete original467440/4670e0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);mapped=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(mapped)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,mapped)
    base=0x10000000;u.mem_map(base,0x10000);stack=base+0x8000;stop=stack+4096
    lib=c.CDLL(str(library.resolve()));f=c.POINTER(c.c_float)
    lib.messiah_pose_quaternion.argtypes=[f,f];lib.messiah_pose_compose.argtypes=[f,f,f]
    rng=random.Random(467440);cases=0
    quats=[[0,0,0,1],[1,0,0,0],[0,1,0,0],[0,0,1,0],[1e-40,0,0,0],[1e30,-1e30,1e30,-1e30]]
    for _ in range(8192):quats.append([rng.uniform(-2,2) for _ in range(4)])
    for q in quats:
        quat=(c.c_float*4)(*q);native=(c.c_float*12)()
        assert not lib.messiah_pose_quaternion(quat,native)
        u.mem_write(base,bytes(quat));u.mem_write(stack,struct.pack('<3I',stop,base,base+256));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x467440,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert bytes(native)==bytes(u.mem_read(base+256,48)),(q,'quaternion',list(native),struct.unpack('<12f',u.mem_read(base+256,48)))
        local=(c.c_float*12)(*[rng.uniform(-1000,1000) for _ in range(12)]);parent=(c.c_float*12)(*[rng.uniform(-1000,1000) for _ in range(12)])
        assert not lib.messiah_pose_compose(local,parent,native)
        u.mem_write(base,bytes(local));u.mem_write(base+128,bytes(parent));u.mem_write(stack,struct.pack('<4I',stop,base,base+128,base+256));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4670e0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert bytes(native)==bytes(u.mem_read(base+256,48)),('compose',list(local),list(parent))
        cases+=1
    return dict(result='PASS',quaternion_cases=cases,compose_cases=cases,scope='Complete original467440 and4670e0 without hooks. All48 output bytes exact for random/basis/extreme nonzero quaternions and arbitrary finite affine matrices. Not complete4699e0 pose evaluation, interpolation, skinning or rendered animation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
