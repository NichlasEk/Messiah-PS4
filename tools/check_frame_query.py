"""Compare full original query17, own and linked phase branches without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;model=actor+1024;resource=actor+2048;linked=actor+4096;stack=actor+32768;stop=actor+60000;u.mem_map(actor,65536)
    u.mem_write(actor+0x10,struct.pack('<I',model));u.mem_write(model+8,struct.pack('<I',resource))
    fn=c.CDLL(str(library.resolve())).messiah_animation_frame_query
    fn.argtypes=[c.c_size_t,c.c_uint32,c.POINTER(c.c_uint32),c.POINTER(c.c_int32)]
    rng=random.Random(17)
    for case in range(8192):
        nodes=0 if case%2 else rng.randrange(1,65536);phase=rng.getrandbits(32);parent=c.c_uint32(rng.getrandbits(32))
        u.mem_write(resource+0x1c,struct.pack('<H',nodes));u.mem_write(actor+0x168,struct.pack('<I',phase));u.mem_write(linked+0x168,struct.pack('<I',parent.value))
        # Invalid unused link proves that nonzero-node branch reads only own phase.
        u.mem_write(actor+0x268,struct.pack('<I',0 if nodes else linked));u.mem_write(linked+0x268,bytes(4))
        u.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,17,rng.randrange(-2147483648,2147483648),actor+8192));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x44e1f0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        value=c.c_int32();assert not fn(nodes,phase,None if nodes else c.byref(parent),c.byref(value))
        assert value.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value,case
    return dict(result='PASS',cases=8192,scope='Full query17 without hooks; own/one-hop linked phases, signed high16, ignored fractional bits and mask, invalid unused link. No linked animation scheduling proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
