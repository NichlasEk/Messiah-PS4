"""Compare prepared camera key sampling with complete original4783a0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768;stop=base+49152;output=base+8192
    fn=c.CDLL(str(library.resolve())).messiah_camera_path_sample
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_float,c.c_void_p]
    rng=random.Random(4783);cases=4096
    for case in range(cases):
        count=1+case%8;rows=[];time=-30
        for i in range(count):
            ease=[rng.uniform(0,1.5) for _ in range(2)] if case%3 else [0,0]
            rows.append(struct.pack('<i11f',time,*ease,*(rng.uniform(-10000,10000) for _ in range(9))))
            time+=rng.randrange(1,61)
        keys=b''.join(rows);first=-30;last=struct.unpack_from('<i',keys,(count-1)*48)[0]
        t=[first-1,first,last,last+1,rng.uniform(first,last),rng.uniform(first,last),rng.uniform(first,last),rng.uniform(first,last)][(case//8)%8]
        u.mem_write(base,keys);u.mem_write(stack,struct.pack('<IIIfI',stop,base,count,t,output));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4783a0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=c.create_string_buffer(12);source=c.create_string_buffer(keys)
        assert fn(source,count,t,out)==0
        expected=bytes(u.mem_read(output,12))
        assert out.raw==expected,(case,t,struct.unpack('<3f',out.raw),struct.unpack('<3f',expected))
        assert fn(source,count,t,source)==0 and source.raw[:12]==expected
    out=c.create_string_buffer(bytes([0x5a])*12,12)
    assert fn(None,0,0,out)==-1 and out.raw==bytes([0x5a])*12
    return dict(result='PASS',cases=cases,scope='Complete4783a0/4782e0/4781c0/478280 no hooks; prepared keys only. Exact12 output bytes, ease normalization, endpoints/outside range and native alias/error checks. No tangent generation or camera timeline lifecycle.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
