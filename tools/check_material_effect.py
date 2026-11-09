"""Original Call23 full handler and scalar resolver versus native property effects."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scalar_runtime import Scope
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x40000)
    actor=base;instance=base+4096;resource=base+8192;part=base+12288;material=base+16384
    opaddr=base+20480;local=base+24576;glob=base+28672;params=base+32768;frame=base+0x20000;stack=base+0x30000
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    for at,ptr in ((actor+16,instance),(instance+8,resource),(resource+0x28,part),(part+0x20,material),(actor+0x218,local),(0x5d25c8,glob),(frame+8,actor),(frame-0x3a8,opaddr)):put(at,'I',ptr)
    fn=c.CDLL(str(library.resolve())).messiah_model_effect23
    fn.argtypes=[c.POINTER(c.c_uint16),c.POINTER(c.c_float),c.c_void_p,c.c_size_t,c.POINTER(Scope)]
    rng=random.Random(23)
    for case in range(4096):
        tables=[]
        for _ in range(2):
            table=bytearray(32)
            for i in range(4):
                kind=rng.choice([0,1,3,4]);table[i*8+2]=kind
                struct.pack_into('<f' if kind in (1,4) else '<i',table,i*8+4,rng.uniform(-1e6,1e6) if kind in (1,4) else rng.randrange(-2147483648,2147483648))
            tables.append(bytes(table))
        flags=rng.choice([0,1,16,17]);index=rng.randrange(4) if flags else rng.randrange(65536)
        op=bytearray(rng.randbytes(32));op[0]=4;op[1]=flags;struct.pack_into('<I',op,4,23);struct.pack_into('<H',op,8,index)
        parameters=b''.join(struct.pack('<Hf',rng.choice([0,1,16]),float(rng.randrange(4))) for _ in range(4));use_params=case%2
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);pb=c.create_string_buffer(parameters)
        scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(pb) if use_params else None,4,4,4 if use_params else 0)
        for address,data in ((local,tables[0]),(glob,tables[1]),(params,parameters),(opaddr,bytes(op))):u.mem_write(address,data)
        put(0x5ce328,'I',params if use_params else 0);put(material+6,'H',rng.randrange(65536));put(instance+0x88,'f',-123.)
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x452760,0x45ea56,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        out_flags=c.c_uint16(0);value=c.c_float(-123)
        assert not fn(c.byref(out_flags),c.byref(value),bytes(op),32,c.byref(scope))
        assert out_flags.value==struct.unpack('<H',u.mem_read(material+6,2))[0]==0x84d2
        assert bytes(value)==bytes(u.mem_read(instance+0x88,4)),case
    return dict(result='PASS',cases=4096,scope='Full452760..45ea56 Call23 and real44d990, no hooks; flags/float bits, signed literal/local/global/parameter operands, ignored trailing fields. Property update only, not GPU rendering.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
