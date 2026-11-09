"""Compare Call83 raw operands with original454220..45425a, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Request(c.Structure):
    _fields_=[('enabled',c.c_int16),('radius',c.c_float),('set_target',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;frame=base+49152;u.mem_map(base,65536);u.mem_write(base+60000,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_script_nearby_decode;fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Request)]
    rng=random.Random(0x454220)
    for case in range(4096):
        op=bytearray(32);op[0]=4;op[1]=rng.randrange(256)
        struct.pack_into('<HIhh',op,2,rng.choice([0,1,0x8000,65535]),83,rng.randrange(-32768,32768),rng.randrange(-32768,32768))
        u.mem_write(base,bytes(op));u.mem_write(frame+8,struct.pack('<I',base+4096));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.emu_start(base+60000,base+60002,count=1);u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.emu_start(0x454220,0x45425a,count=100);assert u.reg_read(UC_X86_REG_EIP)==0x45425a
        args=bytes(u.mem_read(u.reg_read(UC_X86_REG_ESP),16));expected=(struct.unpack_from('<i',args,4)[0],struct.unpack_from('<f',args,8)[0],args[12])
        out=Request();assert not fn(c.create_string_buffer(bytes(op)),32,c.byref(out))
        assert (out.enabled,out.radius,out.set_target)==expected
    return dict(result='PASS',cases=4096,scope='Original454220..45425a raw signed short conversion and boolean flag, no hooks; scalar flags ignored; stops before nearby function.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
