"""Compare native light projection with original421060 including affine transform."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Projection(c.Structure):
    _fields_=[('position',c.c_float*3),('screen',c.c_float*2),('scale',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    assert bytes(u.mem_read(0x807378,4))==bytes(4)
    base=0x10000000;u.mem_map(base,65536);point=base+4096;outptr=point+128;stack=base+32768;stop=stack+4096
    u.mem_write(stop,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_light_project
    fn.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.POINTER(Projection)]
    rng=random.Random(0x421060);zero=0
    for case in range(8192):
        xyz=(c.c_float*3)(*[rng.uniform(-10000,10000) for _ in range(3)])
        matrix=(c.c_float*12)(*[rng.uniform(-5,5) for _ in range(12)])
        if case%8==0:
            for i in [2,5,8,11]:matrix[i]=0
        projection=c.c_float(rng.choice([0,1,512,rng.uniform(-1000,1000)])).value
        output=Projection();initial=rng.randbytes(64)
        c.memmove(c.byref(output),initial[:12]+initial[40:48]+initial[52:56],24)
        u.mem_write(base+0xa8,struct.pack('<f',projection));u.mem_write(base+0xb0,bytes(matrix))
        u.mem_write(point,bytes(xyz));u.mem_write(outptr,initial)
        u.mem_write(stack,struct.pack('<5I',stop,base,point,outptr,base+0xb0));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x421060,stop,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(xyz,matrix,projection,c.byref(output))
        result=bytes(u.mem_read(outptr,64));expected=result[:12]+result[40:48]+result[52:56]
        assert bytes(output)==expected,(case,bytes(output).hex(),expected.hex())
        assert result[12:40]==initial[12:40] and result[48:52]==initial[48:52] and result[56:]==initial[56:]
        zero+=output.position[2]==0
    return dict(result='PASS',cases=8192,zero_z=zero,scope='Original421060 including467080 without hooks; all output fields byte-exact, zero-Z retained fields included.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
