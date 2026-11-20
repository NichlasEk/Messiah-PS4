"""Compare vector position/component copies, vector copy/add against original45a100, without hooks."""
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
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_vector_operation
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Variables),c.POINTER(Variables),c.c_void_p,c.c_size_t,c.POINTER(Position),c.c_uint32]
    rng=random.Random(18);parameters=0
    for case in range(8192+512):
        codes=(15,25,26,27,32,10,11,12,8,41,28,29,30,51,52,53,54,55,56)
        code=codes[case%len(codes)] if case<8192 else 40
        direction=case & 255
        u.mem_write(actor+8,struct.pack("<I",direction))
        component=code in (41,28,29,30,51,52,53,54,55,56)
        flags=rng.choice([0,16,32,48]);use_params=case%3!=0
        source=rng.choice([0,2]);target=rng.choice([0,2] if code in (10,11,12,32) else [1,3]);table=[]
        second_offset=rng.choice([32,36,40,44]) if code in (10,11,12,32) else 44
        for address in [local,glob]:
            b=bytearray(rng.randbytes(56))
            for i,t in enumerate([2,1,5,4]):b[i*8+2]=t
            struct.pack_into('<I',b,4,32);struct.pack_into('<I',b,20,second_offset)
            if component:
                for at in (12,28):struct.pack_into('<f',b,at,rng.uniform(-10000,10000))
            if code in (10,11,12) or component:
                for at in range(32,56,4):struct.pack_into('<f',b,at,rng.uniform(-1e20,1e20))
            table.append(b);relocated=bytearray(b)
            struct.pack_into('<I',relocated,4,address+32);struct.pack_into('<I',relocated,20,address+second_offset);u.mem_write(address,bytes(relocated))
        # Parameter flags are tested against selector<<4 (different for source/dest).
        parameter=struct.pack('<HfHf',rng.choice([1,16,32,48]),float(source),rng.choice([1,16,32,48]),float(target))
        pb=c.create_string_buffer(parameter);u.mem_write(params,parameter);u.mem_write(0x5ce328,struct.pack('<I',params if use_params else 0))
        op=bytearray(56 if code==8 else 32);op[0]=18;op[1]=flags
        if code==8:op[32:56]=rng.randbytes(24)
        struct.pack_into('<H',op,8,0 if use_params and not flags&16 else source)
        struct.pack_into('<H',op,2 if code in (10,11,12,32) else 4,1 if use_params and not flags&32 else target);struct.pack_into('<H',op,10,code)
        if component:
            if case%2==0:
                flags=(flags&16)|rng.choice((2,32))
                scalar=1 if use_params and not flags&32 else target
            else:
                flags &= 16
                scalar=rng.uniform(-1e4,1e4)
            op[1]=flags
            struct.pack_into('<f',op,4,scalar)
        point=rng.randbytes(12);position=Position();c.memmove(c.addressof(position),point,12);position.valid=1;u.mem_write(actor+0x18,point)
        lb=c.create_string_buffer(bytes(table[0]));gb=c.create_string_buffer(bytes(table[1]));lv=Variables(c.addressof(lb),56,4,56);gv=Variables(c.addressof(gb),56,4,56)
        buf=c.create_string_buffer(bytes(op));relocated_op=bytearray(op)
        if code==8:struct.pack_into("<I",relocated_op,12,base+32)
        u.mem_write(base,bytes(relocated_op));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.reg_write(UC_X86_REG_ESP,frame-8192);u.reg_write(UC_X86_REG_EBP,frame);u.emu_start(0x45a100,0x45ea56,count=2000)
        assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not fn(buf,len(op),c.byref(lv),c.byref(gv),pb if use_params else None,2 if use_params else 0,c.byref(position),direction)
        for address,out in [(local,lb),(glob,gb)]:
            expected=bytearray(u.mem_read(address,56));struct.pack_into('<I',expected,4,32);struct.pack_into('<I',expected,20,second_offset)
            assert out.raw[:56]==bytes(expected),(case,code,flags,use_params)
        parameters+=use_params
    return dict(result='PASS',cases=8704,direction_cases=512,parameter_cases=parameters,scope='Original45a100/44db10 and sub8/10/11/12/15/25..30/32/40/41/51..56, complete local/global tables and payloads; bit copies include arbitrary IEEE patterns; copy/add/subtract/multiply include identical and overlapping payloads with sequential original semantics. No world placement.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
