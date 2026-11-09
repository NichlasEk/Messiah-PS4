"""Byte-exact comparison of original grid sampling before gains/dynamic light."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_3dx_grid import Grid
from native_assets import View

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x200000);point=base+4096;output=point+32;cells=base+8192;stack=base+0x1f0000;reset=stack+4096
    u.mem_write(reset,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_3dx_grid_sample
    fn.argtypes=[c.POINTER(View),c.POINTER(Grid),c.POINTER(c.c_float),c.POINTER(c.c_float)]
    rng=random.Random(0x46bd6c)
    for case in range(8192):
        grid=Grid();grid.parameter=rng.choice([1,3,128,256,1000]);grid.count=1
        for i in range(3):
            grid.dimensions[i]=rng.randrange(2,12);grid.count*=grid.dimensions[i];grid.origin[i]=rng.uniform(-20000,20000)
        xyz=(c.c_float*3)(*[grid.origin[i]+grid.parameter*rng.choice([-1,0,grid.dimensions[i]-1,grid.dimensions[i],rng.uniform(0,grid.dimensions[i])]) for i in range(3)])
        data=(bytes([rng.randrange(256)]*4)*grid.count if case%4==0 else
              bytes([0,127,255,255])*grid.count if case%4==1 else rng.randbytes(grid.count*4))
        source=c.create_string_buffer(data);view=View(data=c.addressof(source),size=len(data))
        u.mem_write(base,bytes(grid.origin)+struct.pack('<I3II',grid.parameter,*grid.dimensions,cells));u.mem_write(point,bytes(xyz));u.mem_write(cells,data)
        u.mem_write(stack,struct.pack('<7I',0,0,point,base,output,0,0));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(reset,reset+2,count=1);u.emu_start(0x46b630,0x46bd6c,count=2000)
        out=(c.c_float*3)();assert not fn(c.byref(view),c.byref(grid),xyz,out)
        expected=bytes(u.mem_read(output,12))
        assert bytes(out)==expected,(case,list(out),struct.unpack('<3f',expected),list(xyz))
    return dict(result='PASS',cases=8192,scope='Original46b630..46bd6c without hooks; three float outputs byte-exact. Excludes gains, dynamic light and saturation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
