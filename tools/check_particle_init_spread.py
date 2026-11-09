"""Compare particle spread with original439db0 and439d30."""
import argparse,ctypes as c,hashlib,json,random,struct,math
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);cached=base+4096;stack=base+32768
    class Random(c.Structure):_fields_=[('words',c.c_uint32*3)]
    fn=c.CDLL(str(library.resolve())).messiah_particle_init_spread
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Random)]
    rng=random.Random(439);extra=0
    for case in range(4096):
        data=bytearray(rng.randbytes(516))
        for i in range(6):
            struct.pack_into('<f',data,0x84+i*4,rng.choice([0.0,-0.0,float("nan"),rng.uniform(-10000,10000)]))
            data[0xb4+i]=rng.choice([0,1,2,255])
        for at in [0x54,0x58,0x5c,0x78,0x7c,0x80]:struct.pack_into('<f',data,at,rng.uniform(-10000,10000))
        seed=[rng.getrandbits(32) for _ in range(3)]
        state=Random((c.c_uint32*3)(*seed));buf=c.create_string_buffer(bytes(data))
        u.mem_write(base,bytes(data));u.mem_write(0x4f70dc,struct.pack('<3I',*seed))
        u.mem_write(stack,struct.pack('<2I',cached,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x439db0,cached,count=1000);assert u.reg_read(UC_X86_REG_EIP)==cached
        assert not fn(buf,516,c.byref(state))
        assert buf.raw[:516]==bytes(u.mem_read(base,516)),case
        assert bytes(state)==bytes(u.mem_read(0x4f70dc,12)),case
        extra+=sum(v!=0 and not math.isnan(v) for v in struct.unpack_from("<6f",data,0x84))
        before=bytes(state);old=buf.raw
        assert fn(buf,515,c.byref(state))==-1 and buf.raw==old and bytes(state)==before
    return dict(result='PASS',cases=4096,active_components=extra,scope='Original439db0 with real439d30; whole516-byte record and RNG exact. All spread modes and signed/zero/NaN amplitudes; position and direction. No earlier constructor or GPU.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
