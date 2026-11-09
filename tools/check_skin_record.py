"""Full original46a820/46a8e0 record skinning comparison, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Vertex(c.Structure):
    _fields_=[('position',c.c_float*3),('weight',c.c_float),('node',c.c_int32),('normal',c.c_float*3)]
class Point(c.Structure):
    _fields_=[('position',c.c_float*3),('uv',c.c_float*2)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);record=base;verts=base+1024;poses=base+2048;out=base+4096;stack=base+8192;stop=stack+1024
    lib=c.CDLL(str(library.resolve()));lib.messiah_skin_record.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Vertex),c.c_size_t,c.POINTER(c.c_float),c.c_size_t,c.c_int,c.POINTER(Point)]
    rng=random.Random(0x46a820);cases=0
    for n in range(4096):
        vs=(Vertex*4)();ms=(c.c_float*48)(*[rng.uniform(-100,100) for _ in range(48)])
        for v in vs:
            for i in range(3):v.position[i]=rng.uniform(-10000,10000)
            v.weight=[0,1,-1,rng.uniform(-2,2)][rng.randrange(4)];v.node=rng.randrange(4)
        refs=[rng.randrange(4),rng.randrange(-1,4),rng.randrange(-1,4)]
        rec=struct.pack('<3h4B',*refs,rng.randrange(256),rng.randrange(256),123,45);buf=c.create_string_buffer(rec)
        u.mem_write(record,rec);u.mem_write(verts,bytes(vs));u.mem_write(poses,bytes(ms))
        for weighted,address in [(0,0x46a8e0),(1,0x46a820)]:
            u.mem_write(out,b'\xa5'*84);u.mem_write(stack,struct.pack('<5I',stop,record,poses,verts,out));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(address,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
            point=Point();assert not lib.messiah_skin_record(buf,len(rec),vs,4,ms,4,weighted,c.byref(point))
            original=bytes(u.mem_read(out,84));assert bytes(point)==original[:12]+original[60:68],(n,weighted)
            assert original[12:60]==b'\xa5'*48 and original[68:]==b'\xa5'*16
            cases+=1
    return dict(result='PASS',cases=cases,scope='Complete46a820 weighted and46a8e0 unweighted, no hooks; position/UV and untouched output fields. No normals, strip topology or rendering.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
