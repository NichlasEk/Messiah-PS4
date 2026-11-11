"""Compare original audio-gated operation5/44/57/77 dispatch to native decoding.

Only terminal audio functions are hooked; original variable and scalar resolvers
execute. Position tokens are compared as raw values, never dereferenced.
"""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path

class Scope(c.Structure):
    _fields_=[('locals',c.c_void_p),('globals',c.c_void_p),('parameters',c.c_void_p),
              ('local_count',c.c_size_t),('global_count',c.c_size_t),('parameter_count',c.c_size_t)]
class Sound(c.Structure):
    _fields_=[('type',c.c_uint32),('id',c.c_uint32),('position',c.c_uint32),
              ('volume',c.c_int32),('parameter',c.c_int32),('actor',c.c_uint8),('enabled',c.c_uint8),('space',c.c_uint8),('valid',c.c_uint8),('index',c.c_uint32),('point',c.c_float*3),('owner',c.c_uint64)]

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EAX,UC_X86_REG_FPCW
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();base=pe.OPTIONAL_HEADER.ImageBase
    u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(base,(len(image)+4095)&~4095);u.mem_write(base,image)
    arena=0x10000000;u.mem_map(arena,0x20000)
    actor=arena;local=arena+0x2000;glob=arena+0x3000;params=arena+0x4000;opaddr=arena+0x5000
    frame=arena+0x10000;stack=arena+0x18000
    def put(at,fmt,*args):u.mem_write(at,struct.pack('<'+fmt,*args))
    for at,value in [(actor+0x218,local),(0x5d25c8,glob),(frame+8,actor),(frame-0x3a8,opaddr)]:put(at,'I',value)
    observed=[]
    def hook(uc,address,size,context):
        sp=uc.reg_read(UC_X86_REG_ESP)
        n={0x48a630:8,0x48a330:2,0x48a400:3,0x48a150:3,0x48a280:3}[address]
        values=struct.unpack('<'+'I'*(n+1),uc.mem_read(sp,4*(n+1)))
        args=list(values[1:])
        if address==0x48a630:args[5]&=255;args[7]&=255
        observed.append((address,args))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,values[0]);uc.reg_write(UC_X86_REG_EAX,query_result if address==0x48a280 else 0)
    for address in [0x48a630,0x48a330,0x48a400,0x48a150,0x48a280]:u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    native=c.CDLL(str(library.resolve()));fn=native.messiah_script_sound_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.c_int,c.POINTER(Sound)]
    rng=random.Random(0x458ca0);total=0;counts={}
    for kind,start in [(5,0x458ca0),(44,0x45c910),(57,0x45d330),(77,0x45e600)]:
        assert struct.unpack_from('<I',image,0x80aedc+kind*4-base)[0]==start
        for case in range(4096):
            enabled=case%7!=0
            query_result=rng.choice([0,1,255]);actor_flags=rng.getrandbits(32)
            put(actor+8,"I",actor_flags)
            tables=[]
            for _ in range(2):
                table=bytearray(64)
                for i in range(8):
                    table[i*8+2]=rng.choice([0,1,4])
                    value=rng.choice([0,1,0x7fffffff,0x80000000,0xffffffff,rng.getrandbits(32)])
                    struct.pack_into('<I',table,i*8+4,value)
                tables.append(bytes(table))
            pb=b''.join(struct.pack('<Hf',rng.choice([0,1,0x10,0x20,0x40]),rng.randrange(8)) for _ in range(8))
            lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);param=c.create_string_buffer(pb)
            use_params=case%2
            scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(param) if use_params else None,8,8,8)
            flags=rng.choice([0,2,4,6,0x10,0x20,0x40,0x60,0x12,0x24,0x46])
            op=bytearray(32);op[0]=kind;op[1]=flags
            struct.pack_into('<I',op,4,rng.getrandbits(32))
            position=rng.choice([-32768,-2,-1,0,1,7])
            a=rng.randrange(8) if flags&(2|0x20) else rng.randrange(-32768,32768)
            b=rng.randrange(8) if flags&(4|0x40) else rng.randrange(-32768,32768)
            if kind==57:position=rng.randrange(8) if flags&(1|0x10) else rng.randrange(-32768,32768)
            struct.pack_into('<hhh',op,8,position,a,0);struct.pack_into('<h',op,2,b)
            for at,data in [(local,tables[0]),(glob,tables[1]),(params,pb),(opaddr,bytes(op))]:u.mem_write(at,data)
            put(0x5ce328,'I',params if use_params else 0);put(0x4eab24,'I',1 if enabled else rng.choice([0,2,0xffffffff]))
            u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_FPCW,0x37f)
            observed.clear();u.emu_start(start,0x45ea56,count=10000)
            assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
            out=Sound();status=fn(bytes(op),32,c.byref(scope),int(enabled),c.byref(out))
            assert status==0,(kind,case,status)
            assert out.type==kind and out.enabled==enabled
            if not enabled:assert not observed
            else:
                pos=actor+24 if out.actor else out.position
                if kind==5:expected=[(0x48a630,[out.id,pos,actor,out.volume&0xffffffff,out.parameter&0xffffffff,out.actor,0,0])]
                elif kind==44:expected=[(0x48a400,[out.id,actor,0])] if out.actor else [(0x48a330,[out.id,out.position])]
                elif kind==57:expected=[(0x48a150,[out.id,actor,out.volume&0xffffffff])]
                else:expected=[(0x48a280,[out.id,0 if out.actor else out.position,actor if out.actor else 0])]
                assert observed==expected,(kind,case,observed,expected)
            if kind==77:
                expected_flags=(actor_flags&~0x4000000)|(0x4000000 if enabled and query_result else 0)
                assert struct.unpack('<I',u.mem_read(actor+8,4))[0]==expected_flags
            total+=1
        counts[str(kind)]=4096
    return {'result':'PASS','comparisons':total,'operation_cases':counts,
            'scope':'Complete original dispatch blocks and real operand resolvers; audio terminal functions hooked. No sound manager, spatial or playback equivalence claim.'}

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('exe',type=Path);parser.add_argument('library',type=Path)
    args=parser.parse_args();print(json.dumps(check(args.exe,args.library),indent=2))
