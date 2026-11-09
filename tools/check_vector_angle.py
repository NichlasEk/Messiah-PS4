"""Compare vector33 angle and magnitude conversion against original45a100, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_actor_variables import Variables
from check_actor_position import Position

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;params=base+16384;frame=base+49152;u.mem_map(base,65536)
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_vector_operation
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Variables),c.POINTER(Variables),c.c_void_p,c.c_size_t,c.POINTER(Position)]
    rng=random.Random(1833);parameters=0
    for case in range(4096):
        code=33;flags=rng.choice([1,3,5,7,17,19,21,23,35,39,55]);use_params=False
        second_offset=44;table=[]
        for address in [local,glob]:
            b=bytearray(56)
            for i,t in enumerate([2,1,5,4]):b[i*8+2]=t
            struct.pack_into('<I',b,4,32);struct.pack_into('<I',b,20,second_offset)
            struct.pack_into('<f',b,12,rng.uniform(-32768,32767))
            struct.pack_into('<f',b,28,rng.uniform(-1e6,1e6))
            table.append(b);relocated=bytearray(b)
            struct.pack_into('<I',relocated,4,address+32);struct.pack_into('<I',relocated,20,address+second_offset);u.mem_write(address,bytes(relocated))
        pb=None;u.mem_write(0x5ce328,struct.pack('<I',0))
        op=bytearray(32);op[0]=18;op[1]=flags
        struct.pack_into('<H',op,8,rng.choice([0,2]))
        struct.pack_into('<h',op,2,1 if flags&2 else rng.randrange(-32768,32768))
        struct.pack_into('<f',op,4,3 if flags&4 else rng.uniform(-10000,10000))
        struct.pack_into('<H',op,10,33)
        point=rng.randbytes(12);position=Position();c.memmove(c.addressof(position),point,12);position.valid=1;u.mem_write(actor+0x18,point)
        lb=c.create_string_buffer(bytes(table[0]));gb=c.create_string_buffer(bytes(table[1]));lv=Variables(c.addressof(lb),56,4,56);gv=Variables(c.addressof(gb),56,4,56)
        buf=c.create_string_buffer(bytes(op));u.mem_write(base,bytes(op));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.reg_write(UC_X86_REG_ESP,frame-8192);u.reg_write(UC_X86_REG_EBP,frame);u.emu_start(0x45a100,0x45ea56,count=2000)
        assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not fn(buf,32,c.byref(lv),c.byref(gv),pb if use_params else None,2 if use_params else 0,c.byref(position))
        for address,out in [(local,lb),(glob,gb)]:
            expected=bytearray(u.mem_read(address,56));struct.pack_into('<I',expected,4,32);struct.pack_into('<I',expected,20,second_offset)
            assert out.raw[:56]==bytes(expected),(case,code,flags,use_params)
        parameters+=use_params
    return dict(result='PASS',cases=4096,scope='Original45a100 vector33 with real operand resolvers and x87 trigonometry; immediate/local/global angles and magnitudes, whole local/global tables compared exactly. No world lifecycle proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
