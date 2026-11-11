"""Compare full original SetFrame45b910..45ea56 and real scalar resolver, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scalar_runtime import Scope

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536)
    actor=base+4096;local=base+8192;glob=base+12288;parameters=base+16384;frame=base+49152
    u.mem_write(0x5d25c8,struct.pack('<I',glob));u.mem_write(base+60000,b'\xdb\xe3')
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_script_set_frame_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint32)]
    rng=random.Random(0x45b910);parameter_cases=0
    for case in range(8192):
        flags=(0,1,16,17)[case%4]
        integer=rng.randrange(-2147483648,2147483648) if not flags else 0
        bits=rng.choice([0,0x80000000,0x3f000000,0xbf000000,0x4f000000,0xcf000000,0x7f800000,0xff800000,0x7fc00000,rng.getrandbits(32)])
        entry=struct.pack('<HBBI',0,(0,1,4)[case%3],0,bits)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry)
        use_parameters=case%5!=0
        param=struct.pack('<HI',(0,1,16)[case%3],bits if case%3==0 else 0)
        pb=c.create_string_buffer(param)
        scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(pb) if use_parameters else None,1,1,int(use_parameters))
        before=bytearray(rng.randbytes(0x274));struct.pack_into('<I',before,0x218,local)
        u.mem_write(actor,bytes(before));u.mem_write(local,entry);u.mem_write(glob,entry)
        u.mem_write(parameters,param);u.mem_write(0x5ce328,struct.pack('<I',parameters if use_parameters else 0))
        op=bytearray(32);op[0]=28;op[1]=flags;struct.pack_into('<i',op,4,integer)
        u.mem_write(base,bytes(op));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.emu_start(base+60000,base+60002,count=1)
        u.emu_start(0x45b910,0x45ea56,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        out=c.c_uint32(123);buf=c.create_string_buffer(bytes(op))
        assert not fn(buf,32,c.byref(scope),c.byref(out)),case
        expected=struct.unpack('<I',u.mem_read(actor+0x168,4))[0]
        assert out.value==expected,(case,flags,hex(bits),hex(out.value),hex(expected))
        struct.pack_into('<I',before,0x168,expected)
        assert bytes(u.mem_read(actor,len(before)))==bytes(before)
        parameter_cases+=int(use_parameters and flags==1)
    return {'result':'PASS','cases':8192,'parameter_local_cases':parameter_cases,'scope':'Full original45b910..45ea56 with real44d990 resolver, no hooks. Immediate/local/global/CallSub operands, signed-int-to-float rounding, arbitrary float bits including NaN/infinity, x86 integer conversion and low16 phase wrapping. Entire actor unchanged except168. No frame scheduling claim.'}
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
