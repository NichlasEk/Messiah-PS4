"""Compare native vector preparation with original43b242..43b317, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);vectors=base+4096;matrix=base+8192;args=base+12288;stack=base+32768
    fn=c.CDLL(str(library.resolve())).messiah_particle_init_vectors
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_void_p,c.c_void_p]
    rng=random.Random(467080)
    for case in range(4096):
        data=bytearray(rng.randbytes(516));data[0xcd]=case%2;data[0xfa]=(case//2)%2
        values=struct.pack('<18f',*[rng.uniform(-10000,10000) for _ in range(18)])
        source=c.create_string_buffer(values);buf=c.create_string_buffer(bytes(data))
        active=case%3!=0
        u.mem_write(base,bytes(data));u.mem_write(vectors,values[:24]);u.mem_write(matrix,values[24:])
        u.mem_write(args+12,struct.pack('<3I',vectors,vectors+12,matrix if active else 0))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_EBX,args)
        u.emu_start(0x43b242,0x43b317,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x43b317
        assert not fn(buf,516,source,c.byref(source,12),c.byref(source,24) if active else None)
        assert buf.raw[:516]==bytes(u.mem_read(base,516)),case
        old=buf.raw
        assert fn(buf,515,source,c.byref(source,12),None)==-1 and buf.raw==old
    return dict(result='PASS',cases=4096,scope='Original43b242..43b317 including real467080/467020; finite affine matrices, null/bypass branches and cd history; whole516-byte match. No resource/eligibility/VM integration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
