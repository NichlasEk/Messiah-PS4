"""Compare original player-matrix camera alignment including real4210c0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);camera=base;player=base+4096;stack=base+32768
    u.mem_write(0x715398,struct.pack('<I',player))
    fn=c.CDLL(str(library.resolve())).messiah_camera_align_player
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4c0071)
    for case in range(4096):
        matrix=[rng.uniform(-2,2) for _ in range(12)]
        if case%4==0:matrix[6]=rng.choice([-1,1,0,-0.0,0.9999999403953552,-0.9999999403953552,1.0000001192092896,-1.0000001192092896])
        if case%8==0:matrix[0]=matrix[8]=-1
        matrix=struct.pack('<12f',*matrix)
        before=bytearray(rng.randbytes(512));u.mem_write(camera,bytes(before));u.mem_write(player+0x78,matrix)
        u.mem_write(0x717c70,rng.randbytes(4));u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,camera)
        u.emu_start(0x4c0071,0x4c00b2,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4c00b2
        euler=c.create_string_buffer(12);yaw=c.c_float(123)
        assert fn(matrix,euler,c.byref(yaw))==0
        assert euler.raw==bytes(u.mem_read(camera+0x94,12)),(case,struct.unpack('<12f',matrix),struct.unpack('<3f',euler.raw),struct.unpack('<3f',u.mem_read(camera+0x94,12)))
        assert bytes(yaw)==bytes(u.mem_read(0x717c70,4))==bytes(4)
        before[0x94:0xa0]=euler.raw;assert bytes(before)==bytes(u.mem_read(camera,512))
    bad=c.create_string_buffer(matrix);struct.pack_into('<f',bad,24,float('nan'));before=euler.raw;yaw.value=123
    assert fn(bad,euler,c.byref(yaw))==-1 and euler.raw==before and yaw.value==123
    return dict(result='PASS',cases=4096,scope='Original4c0071..4c00b2 including complete4210c0, no hooks. Whole camera and yaw global exact; signed zero, cosine sign selection, singular and out-of-range finite matrix6. Native computes only middle angle used by camera.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
