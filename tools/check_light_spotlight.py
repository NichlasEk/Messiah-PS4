"""Verify original spotlight plane preparation including direction transform."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_accumulate import Light

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);matrixptr=base+4096;stack=base+32768;stop=stack+4096
    u.mem_write(stop,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_light_spotlight
    fn.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(Light)]
    rng=random.Random(0x4cdf90)
    for case in range(8192):
        light=Light();c.memmove(c.byref(light),rng.randbytes(c.sizeof(light)),c.sizeof(light))
        for i in range(3):light.projected.position[i]=rng.uniform(-10000,10000)
        light.extent=rng.choice([0,1,-1,rng.uniform(-1000,1000)])
        direction=(c.c_float*3)(*[rng.uniform(-1,1) for _ in range(3)])
        if case%8==0:direction=(c.c_float*3)(0,0,0)
        matrix=(c.c_float*12)(*[rng.uniform(-5,5) for _ in range(12)])
        initial=bytes(light);data=bytearray(rng.randbytes(512))
        data[0xa4:0xb0]=bytes(light.projected.position);data[0x11c:0x128]=bytes(direction)
        struct.pack_into('<f',data,0x184,light.extent)
        u.mem_write(base,bytes(data));u.mem_write(matrixptr,bytes(matrix));u.mem_write(stack,struct.pack('<3I',stop,base,matrixptr));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x4cdf90,stop,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(direction,matrix,c.byref(light))
        expected=bytes(u.mem_read(base+0x164,32))
        assert bytes(light.planes)==expected,(case,bytes(light.planes).hex(),expected.hex())
        assert bytes(light.planes[0])[:12]==bytes(u.mem_read(base+0x128,12))
        before=Light.planes.offset;after=before+32
        assert bytes(light)[:before]==initial[:before] and bytes(light)[after:]==initial[after:]
    return dict(result='PASS',cases=8192,scope='Complete4cdf90 plus467020 without hooks; both planes byte-exact including zero direction and signed extent; unrelated native fields preserved.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
