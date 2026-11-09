"""Compare original grid coordinate preparation with native extended fractions."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_3dx_grid import Grid
class Position(c.Structure):
    _fields_=[('base',c.c_size_t),('cell',c.c_int32*3),('fraction',c.c_longdouble*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_ECX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);point=base+4096;stack=base+32768;dump=base+60000;scratch=base+61000
    # Only inspect x87 stack after the tested original prefix; no hooks.
    u.mem_write(dump,b'\xdb\x3d'+struct.pack('<I',scratch)+b'\xdb\x3d'+struct.pack('<I',scratch+16))
    fn=c.CDLL(str(library.resolve())).messiah_3dx_grid_position;fn.argtypes=[c.POINTER(Grid),c.POINTER(c.c_float),c.POINTER(Position)]
    rng=random.Random(0x46b630);clamped=0
    for case in range(8192):
        grid=Grid();grid.parameter=rng.choice([1,3,128,256,1000]);grid.count=1
        for i in range(3):grid.dimensions[i]=rng.randrange(2,128);grid.count*=grid.dimensions[i];grid.origin[i]=rng.uniform(-20000,20000)
        xyz=(c.c_float*3)(*[grid.origin[i]+grid.parameter*rng.choice([-1,0,grid.dimensions[i]-1,grid.dimensions[i],rng.uniform(0,grid.dimensions[i])]) for i in range(3)])
        u.mem_write(base,bytes(grid.origin)+struct.pack('<I3II',grid.parameter,*grid.dimensions,base+8192));u.mem_write(point,bytes(xyz))
        u.mem_write(stack,struct.pack('<7I',0,point,point,base,0,0,0));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46b630,0x46b821,count=1000)
        sp=u.reg_read(UC_X86_REG_ESP);cells=[struct.unpack('<i',u.mem_read(sp+0xcc,4))[0],c.c_int32(u.reg_read(UC_X86_REG_EBP)).value,c.c_int32(u.reg_read(UC_X86_REG_ECX)).value]
        z=struct.unpack('<d',u.mem_read(sp+0xe0,8))[0]
        u.emu_start(dump,dump+12,count=2)
        out=Position();assert not fn(c.byref(grid),xyz,c.byref(out))
        assert list(out.cell)==cells,(case,list(out.cell),cells)
        assert out.base==(cells[2]*grid.dimensions[1]+cells[1])*grid.dimensions[0]+cells[0]
        for i in range(2):
            actual=c.string_at(c.addressof(out)+Position.fraction.offset+i*c.sizeof(c.c_longdouble),10)
            expected=bytes(u.mem_read(scratch+16*i,10));assert actual==expected,(case,i,actual.hex(),expected.hex())
        assert out.fraction[2]==z,(case,out.fraction[2],z)
        clamped+=any(x==0 for x in out.fraction)
        # Original prefix leaves another x87 value: reset between independent calls.
        u.mem_write(dump+32,b'\xdb\xe3');u.emu_start(dump+32,dump+34,count=1)
    return dict(result='PASS',cases=8192,zero_fraction_cases=clamped,scope='Original46b630..46b821 coordinate preparation no hooks. x/y80-bit fractions and z64-bit fraction compared. Subsequent channel interpolation not included.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
