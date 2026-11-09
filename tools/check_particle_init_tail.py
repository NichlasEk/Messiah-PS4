"""Compare final particle initialization stage with original43b9e8 and439d30."""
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
    fn=c.CDLL(str(library.resolve())).messiah_particle_init_tail
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(Random)]
    rng=random.Random(439);extra=0
    for case in range(4096):
        data=bytearray(rng.randbytes(516));data[0x148]=rng.choice([0,1,255]);data[0x149]=rng.choice([0,1,255])
        for i in range(3):struct.pack_into('<I',data,0x114+i*4,rng.choice([0,0,1,0xffffffff]))
        struct.pack_into('<I',data,0x1f8,cached)
        frames=rng.choice([1,8,256,65536,2147483647]);seed=[rng.getrandbits(32) for _ in range(3)]
        state=Random((c.c_uint32*3)(*seed));buf=c.create_string_buffer(bytes(data))
        u.mem_write(base,bytes(data));u.mem_write(cached,struct.pack('<I',frames));u.mem_write(0x4f70dc,struct.pack('<3I',*seed))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,base)
        u.emu_start(0x43b9e8,0x43af7a,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x43af7a
        assert not fn(buf,516,frames,c.byref(state))
        assert buf.raw[:516]==bytes(u.mem_read(base,516)),case
        assert bytes(state)==bytes(u.mem_read(0x4f70dc,12)),case
        extra+=bool(data[0x148] and not data[0x149])
        bad=bytearray(data);bad[0x148]=1;bad[0x149]=0;badbuf=c.create_string_buffer(bytes(bad));before=bytes(state)
        assert fn(badbuf,516,0,c.byref(state))==-1 and badbuf.raw[:516]==bytes(bad) and bytes(state)==before
    return dict(result='PASS',cases=4096,random_frame_cases=extra,scope='Original43b9e8..43af7a with real439d30, no hooks; entire516-byte record and shared animation RNG compare exactly. No earlier constructor stages, allocation, scene eligibility or GPU.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
