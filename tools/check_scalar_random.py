"""Compare complete459580 scalar31 dispatch/resolvers/RNG against native."""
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
    actor=base;opaddr=base+4096;local=base+8192;glob=base+12288;params=base+16384;frame=base+0x20000;stack=base+0x30000
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    for at,ptr in ((actor+0x218,local),(0x5d25c8,glob),(frame+8,actor),(frame-0x3a8,opaddr)):put(at,'I',ptr)
    fn=c.CDLL(str(library.resolve())).messiah_scalar_random_operation
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint32)]
    rng=random.Random(31)
    for case in range(4096):
        tables=[]
        for _ in range(2):
            table=bytearray(32)
            for i in range(4):
                table[i*8+2]=0 if i==3 else rng.choice([1,4])
                struct.pack_into('<i' if i==3 else '<f',table,i*8+4,rng.randrange(-2147483648,2147483648) if i==3 else rng.uniform(-1e30,1e30))
            tables.append(bytes(table))
        flags=rng.choice([0,1,16,17])|rng.choice([0,2,32,34]);index=rng.randrange(3)
        op=bytearray(rng.randbytes(32));op[0]=17;op[1]=flags;struct.pack_into('<HH',op,8,index,31)
        struct.pack_into('<f',op,4,float(rng.randrange(4)) if flags&0x22 else rng.uniform(-1e30,1e30))
        parameters=b''.join(struct.pack('<Hf',rng.choice([1,16]),float(rng.randrange(3) if i<3 else 3)) for i in range(4));use_params=case%2
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);pb=c.create_string_buffer(parameters)
        scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(pb) if use_params else None,4,4,4 if use_params else 0)
        state=(c.c_uint32*3)(*[rng.getrandbits(32) for _ in range(3)])
        for address,data in ((local,tables[0]),(glob,tables[1]),(params,parameters),(opaddr,bytes(op)),(0x4f70f4,bytes(state))):u.mem_write(address,data)
        put(0x5ce328,'I',params if use_params else 0)
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x459580,0x45ea56,count=3000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not fn(bytes(op),32,c.byref(scope),state)
        assert lb.raw[:32]==bytes(u.mem_read(local,32)),case
        assert gb.raw[:32]==bytes(u.mem_read(glob,32)),case
        assert bytes(state)==bytes(u.mem_read(0x4f70f4,12)),case
    return dict(result='PASS',cases=4096,scope='Complete scalar31 dispatch with real44db10/44d990/4408d0, no hooks; exact whole tables and RNG state, locals/globals/parameters, integer-source float rounding. No scheduler proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
