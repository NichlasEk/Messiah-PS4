"""Compare complete Call157 handler457370..45ea56 including real scalar resolver."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from check_scalar_runtime import Scope
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;frame=base+49152
    u.mem_map(base,65536);u.mem_write(base+60000,b'\xdb\xe3')
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
    fn=c.CDLL(str(library.resolve())).messiah_script_ai_vision_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint8)]
    rng=random.Random(157)
    for case in range(8192):
        flags=(0,1,16)[case%3];integer=rng.randrange(-32768,32768) if not flags else 0
        bits=rng.choice([0,0x80000000,0x3f000000,0xbf000000,0x4f000000,0xcf000000,0x7f800000,0xff800000,0x7fc00000,rng.getrandbits(32)])
        entry=struct.pack('<HBBI',0,(0,1,4)[(case//3)%3],0,bits)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry);scope=Scope(c.addressof(lb),c.addressof(gb),None,1,1,0)
        op=bytearray(32);op[0]=4;op[1]=flags;struct.pack_into('<IhHI',op,4,157,integer,rng.choice([0,1,0x8000,65535]),0)
        struct.pack_into('<I',op,24,rng.getrandbits(32))
        u.mem_write(base,bytes(op));u.mem_write(local,entry);u.mem_write(glob,entry)
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.emu_start(base+60000,base+60002,count=1);u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.emu_start(0x457370,0x45ea56,count=5000)
        assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        expected=u.mem_read(0x4f710c,1)[0]
        enabled=c.c_uint8(77);source=c.create_string_buffer(bytes(op))
        assert not fn(source,32,c.byref(scope),c.byref(enabled))
        assert enabled.value==expected,(case,enabled.value,expected)
    return dict(result='PASS',cases=8192,scope='Complete original457370 Call157 handler with real44d990 resolver, no hooks; immediate/local/global operands including nonfinite and high-bit values. Compares final4f710c byte; no UI rendering proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
