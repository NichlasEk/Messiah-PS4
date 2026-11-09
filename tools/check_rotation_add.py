"""Compare full original type12, including scalar resolver and float stores, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scalar_runtime import Scope
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;op_ptr=actor+1024;local=actor+2048;glob=actor+4096;params=actor+8192;frame=actor+49152;stack=frame-8192;u.mem_map(actor,65536)
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
    fn=c.CDLL(str(library.resolve())).messiah_script_rotation_add;fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_float)]
    rng=random.Random(12)
    for case in range(8192):
        tables=[]
        for table in range(2):
            data=bytearray(24)
            for j in range(3):
                integer=case%3==0;data[j*8+2]=0 if integer else 1
                struct.pack_into('<i' if integer else '<f',data,j*8+4,rng.randrange(-2147483648,2147483648) if integer else rng.uniform(-10000,10000))
            tables.append(bytes(data))
        parameters=bytearray(18)
        for j in range(3):
            kind=rng.choice([0,1,16]);struct.pack_into('<Hf',parameters,6*j,kind,rng.uniform(-100,100) if not kind else float(j))
        use_params=case%4==0;u.mem_write(0x5ce328,struct.pack('<I',params if use_params else 0));u.mem_write(params,bytes(parameters))
        op=bytearray(32);op[0]=12
        for j,offset in enumerate([4,8,10]):
            mode=rng.choice([0,1,16,17]);op[1]|=mode<<j;struct.pack_into('<i' if j==0 else '<h',op,offset,j if mode else rng.randrange(-2147483648 if j==0 else -32768,2147483648 if j==0 else 32768))
        velocity=(c.c_float*3)(*[rng.uniform(-1e8,1e8) for _ in range(3)])
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);pb=c.create_string_buffer(bytes(parameters))
        scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(pb) if use_params else None,3,3,3 if use_params else 0)
        u.mem_write(local,tables[0]);u.mem_write(glob,tables[1]);u.mem_write(op_ptr,bytes(op));u.mem_write(actor+0x60,bytes(velocity))
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',op_ptr));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x459170,0x45ea56,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not fn(bytes(op),32,c.byref(scope),velocity)
        assert bytes(velocity)==bytes(u.mem_read(actor+0x60,12)),case
        assert bytes(u.mem_read(local,24))==tables[0] and bytes(u.mem_read(glob,24))==tables[1]
    return dict(result='PASS',cases=8192,scope='Full459170..45ea56 type12 with actual44d990, no hooks. Signed int32/word inputs, local/global/immediate/CallSub parameters, integer/float tables, selector precedence and exact float output. No scheduling proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
