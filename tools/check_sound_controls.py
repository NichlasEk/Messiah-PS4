"""Compare original48a150/280/330/400 control over ordered active sound records."""
import argparse
import ctypes as c
import hashlib
import json
import random
import struct
from pathlib import Path

class Instance(c.Structure):
    _fields_=[('id',c.c_uint32),('owner',c.c_uint64),('attachment',c.c_uint64),
              ('position',c.c_float*3),('centibels',c.c_int16),('loop',c.c_uint8),
              ('spatial',c.c_uint8),('started',c.c_uint8),('stopping',c.c_uint8)]

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EDX,UC_X86_REG_FPCW
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();base=pe.OPTIONAL_HEADER.ImageBase
    u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(base,(len(image)+4095)&~4095);u.mem_write(base,image)
    arena=0x10000000;u.mem_map(arena,65536);stack=arena+32768;stop=arena+60000;point=arena+16000
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    stops=[];chosen=[]
    matches={0x48a1b2:UC_X86_REG_EAX,0x48a432:UC_X86_REG_EDX,0x48a482:UC_X86_REG_EDX,
             0x48a4d8:UC_X86_REG_EDX,0x48a3a7:UC_X86_REG_EDX,0x48a2ec:UC_X86_REG_EDX,0x48a318:UC_X86_REG_EDX}
    def hook(uc,address,size,context):
        if address in matches:
            chosen.append((uc.reg_read(matches[address])-arena)//512);return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,value=struct.unpack('<II',uc.mem_read(sp,8));stops.append(value)
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret);uc.reg_write(UC_X86_REG_EAX,0)
    for address in [0x41ad50,*matches]:u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_sound_control
    fn.argtypes=[c.POINTER(Instance),c.c_size_t,c.c_uint,c.c_uint32,c.c_uint64,c.c_uint64,
                 c.POINTER(c.c_float),c.c_int32,c.POINTER(c.c_size_t),c.POINTER(c.c_uint8)]
    rng=random.Random(0x48a150);total=0
    mapping={'id':(140,4),'owner':(224,4),'attachment':(228,4),'position':(232,12),
             'centibels':(220,2),'loop':(196,1),'spatial':(197,1),'started':(222,1),'stopping':(223,1)}
    for mode,start in [('volume',0x48a150),('stop_actor',0x48a400),('stop_position',0x48a330),
                       ('playing_actor',0x48a280),('playing_position',0x48a280)]:
        for case in range(4096):
            count=rng.randrange(7);items=(Instance*count)();before=[]
            for i in range(count):
                v=items[i];v.id=rng.randrange(4);v.owner=rng.randrange(3);v.attachment=rng.randrange(3)
                for k in range(3):v.position[k]=rng.choice([0.,.001,.009,.01,.02,10.,float('nan'),float('inf')])
                v.centibels=rng.randrange(-32768,32768)
                v.loop=rng.randrange(3);v.spatial=rng.choice([0,1,2,255]);v.started=rng.choice([0,1,2]);v.stopping=rng.randrange(3)
                original=bytearray(rng.randbytes(264))
                for name,(offset,length) in mapping.items():
                    field=getattr(Instance,name).offset
                    rawfield=bytes(v)[field:field+(8 if name in ('owner','attachment') else length)]
                    original[offset:offset+length]=rawfield[:length]
                struct.pack_into('<II',original,256,1000+i,arena+(i+1)*512 if i+1<count else 0)
                u.mem_write(arena+i*512,bytes(original));before.append(bytes(v))
            put(0x717c74,'I',arena if count else 0)
            ident=rng.choice([0,1,2,3,65535]) if mode!='volume' else rng.randrange(4)
            owner=rng.randrange(3);attachment=rng.randrange(3)
            volume=rng.choice([0,1,50,100,-1,101,-2147483648,2147483647,rng.randrange(-100000,100000)])
            position=(c.c_float*3)(*[rng.choice([0.,.001,.01,10.,float('nan')]) for _ in range(3)])
            u.mem_write(point,bytes(position));pos=position if mode.endswith('position') else None
            if mode=='volume':args=[ident,owner,volume&0xffffffff];op=57
            elif mode=='stop_actor':args=[ident,owner,attachment];op=44
            elif mode=='stop_position':args=[ident,point];op=44
            else:args=[ident,point if pos is not None else 0,owner];op=77
            put(stack,'I'*(len(args)+1),stop,*args);u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_FPCW,0x37f)
            stops.clear();chosen.clear();u.emu_start(start,stop,count=5000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            out=c.c_size_t(999);stop_buffer=c.c_uint8(99)
            assert not fn(items,count,op,ident,owner,attachment,pos,volume,c.byref(out),c.byref(stop_buffer))
            # Some match hooks execute before an owner check; keep only the
            # branch that actually commits/matches for actor controls.
            if op==77:assert (out.value!=c.c_size_t(-1).value)==bool(u.reg_read(UC_X86_REG_EAX)&255)
            assert stop_buffer.value==len(stops),(mode,case,'stop',stop_buffer.value,stops)
            for i in range(count):
                expected=bytearray(before[i]);actual=bytes(items[i])
                for name,(offset,length) in mapping.items():
                    field=getattr(Instance,name).offset
                    rawfield=bytes(u.mem_read(arena+i*512+offset,length))
                    if name in ('owner','attachment'):rawfield+=b'\0'*4
                    expected[field:field+len(rawfield)]=rawfield
                assert actual==expected,(mode,case,i,bytes(items[i]),bytes(expected))
            total+=1
    return {'result':'PASS','comparisons':total,
            'scope':'Complete original control functions over0..6 linked sound records; only low-level buffer-stop hooked. Exact represented flags/ownership/centibels, queries, NaN and epsilon boundaries. No attenuation/pitch/play-start scheduling claim.'}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
