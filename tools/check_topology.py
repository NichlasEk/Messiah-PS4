"""Capture triangle submissions from complete original46a940/46a9f0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Triangle(c.Structure):
    _fields_=[('index',c.c_uint32*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);part=base;table=base+256;verts=0x11000000;stack=base+0x8000;stop=stack+4096;sink=stop+16
    u.mem_write(sink,b'\xc3');u.mem_write(0x4fd9e0,struct.pack('<I',sink));captured=[]
    def capture(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP);ptrs=struct.unpack('<3I',uc.mem_read(sp+4,12))
        assert all(p>=verts and (p-verts)%76==0 for p in ptrs)
        captured.append(tuple((p-verts)//76 for p in ptrs))
    u.hook_add(UC_HOOK_CODE,capture,begin=sink,end=sink)
    lib=c.CDLL(str(library.resolve()));lib.messiah_topology_rows.argtypes=[c.c_size_t,c.POINTER(Triangle),c.c_size_t]
    lib.messiah_topology_indexed.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Triangle),c.c_size_t]
    cases=triangles=0;rng=random.Random(0x46a940)
    for n in range(1,257):
        captured.clear();u.mem_write(stack,struct.pack('<6I',stop,0,0,verts+n*76,verts+n*76,n));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46a940,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=(Triangle*(n*2))();assert not lib.messiah_topology_rows(n,out,len(out))
        assert [tuple(t.index) for t in out]==captured;cases+=1;triangles+=len(out)
    for n in range(257):
        refs=[tuple(rng.randrange(65536) for _ in range(3)) for _ in range(n)]
        data=b''.join(struct.pack('<3H',*r) for r in refs);buf=c.create_string_buffer(data)
        u.mem_write(table,data);u.mem_write(part+2,struct.pack('<H',n));u.mem_write(part+24,struct.pack('<I',table));captured.clear()
        u.mem_write(stack,struct.pack('<3I',stop,part,verts));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46a9f0,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=(Triangle*n)();assert not lib.messiah_topology_indexed(buf,len(data),n,65536,out,n)
        assert [tuple(t.index) for t in out]==captured==refs;cases+=1;triangles+=n
    return dict(result='PASS',cases=cases,triangles=triangles,scope='Complete46a940 cyclic row joins and46a9f0 explicit triples; only triangle submission callback replaced by pointer capture. No LOD, clipping, shared seams or rendering.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
