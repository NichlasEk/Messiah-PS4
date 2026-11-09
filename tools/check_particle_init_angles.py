"""Compare particle angular initialization with original43b31f and439d30."""
import argparse,ctypes as c,hashlib,json,random,struct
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
    fn=c.CDLL(str(library.resolve())).messiah_particle_init_angles
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Random)]
    rng=random.Random(439);extra=0
    for case in range(4096):
        data=bytearray(rng.randbytes(516))
        for i in range(3):
            baseoff=0x15e+i*10
            for off in [baseoff+6,baseoff+8]:struct.pack_into('<H',data,off,rng.choice([0,0,1,65535]))
            for off in [baseoff+2,baseoff+4]:struct.pack_into('<h',data,off,rng.choice([-32768,-32767,-3,-1,0,1,3,32767,rng.randrange(-32768,32768)]))
        seed=[rng.getrandbits(32) for _ in range(3)]
        state=Random((c.c_uint32*3)(*seed));buf=c.create_string_buffer(bytes(data))
        u.mem_write(base,bytes(data));u.mem_write(0x4f70dc,struct.pack('<3I',*seed))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,base)
        u.emu_start(0x43b31f,0x43b8ed,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x43b8ed
        assert not fn(buf,516,c.byref(state))
        assert buf.raw[:516]==bytes(u.mem_read(base,516)),case
        assert bytes(state)==bytes(u.mem_read(0x4f70dc,12)),case
        extra+=any(struct.unpack_from("<H",data,off)[0] for off in [0x164,0x16e,0x178])
        before=bytes(state);old=buf.raw
        assert fn(buf,515,c.byref(state))==-1 and buf.raw==old and bytes(state)==before
    return dict(result='PASS',cases=4096,active_cases=extra,scope='Original43b31f..43b8ed with real439d30; whole516-byte record and RNG exact. Signed word rounding/wrapping, baseline copies and shared166 angular gate. No earlier constructor or GPU.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
