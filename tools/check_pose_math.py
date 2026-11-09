"""Compare skeleton matrix primitives with complete original467440/4670e0."""
import argparse,ctypes as c,hashlib,json,random,struct,math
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
    lib.messiah_pose_interpolate.argtypes=[f,f,c.c_float,f]
    rng=random.Random(467440);cases=0;interpolations=0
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
        av=[rng.uniform(-1,1) for _ in range(4)];bv=[rng.uniform(-1,1) for _ in range(4)]
        def unit(v):
            norm=math.sqrt(sum(x*x for x in v));return [x/norm for x in v]
        av=unit(av);bv=unit(bv)
        if cases%8==0:bv=av
        elif cases%8==1:bv=[-x for x in av]
        elif cases%8==2:av=[x*4 for x in av];bv=av
        elif cases%8 in (3,4):
            bits=struct.unpack('<I',struct.pack('<f',1-0.00001))[0]+(cases%8-3)
            w=struct.unpack('<f',struct.pack('<I',bits))[0]
            av=[0,0,0,1];bv=[0,0,math.sqrt(1-w*w),w]
        elif cases%8==5:av=[0,0,0,0];bv=[0,0,0,0]
        left=(c.c_float*4)(*av);right=(c.c_float*4)(*bv);blend=(c.c_float*4)()
        for fraction in (0,1,0.5,rng.uniform(-2,3)):
            fraction=c.c_float(fraction).value
            assert not lib.messiah_pose_interpolate(left,right,fraction,blend)
            u.mem_write(base,bytes(left));u.mem_write(base+128,bytes(right))
            u.mem_write(stack,struct.pack('<3IfI',stop,base,base+128,fraction,base+256));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x467220,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
            assert bytes(blend)==bytes(u.mem_read(base+256,16)),('interpolate',list(left),list(right),fraction,list(blend),struct.unpack('<4f',u.mem_read(base+256,16)))
            interpolations+=1
        cases+=1
    return dict(result='PASS',quaternion_cases=cases,compose_cases=cases,interpolation_cases=interpolations,scope='Complete original467440,4670e0 and467220 without hooks. Interpolation covers spherical/linear, antipodal, unnormalized and extrapolation cases. All48 output bytes exact for random/basis/extreme nonzero quaternions and arbitrary finite affine matrices. Not complete4699e0 pose evaluation, frame sampling, skinning or rendered animation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
