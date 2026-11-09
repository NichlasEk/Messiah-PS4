"""Compare borrowed animation concatenation with original 440700 (allocator/free only)."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_animation import Animation, Track

class Sequence(c.Structure):
    _fields_=[('parts',c.POINTER(Animation)),('part_count',c.c_size_t),('field0',c.c_uint16),('track_count',c.c_uint16),('sample_count',c.c_uint16),('field4',c.c_uint32)]

def check(exe,folder,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EAX,UC_X86_REG_EIP
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;heap=0x11000000;stack=0x12008000;alloc=0x12000000;free=alloc+16;stop=alloc+32
    u.mem_map(base,0x1000000);u.mem_map(heap,0x1000000);u.mem_map(alloc,65536)
    u.mem_write(alloc,b'\xc3');u.mem_write(free,b'\xc3')
    u.mem_write(0x4fda64,struct.pack('<I',alloc));u.mem_write(0x4fda6c,struct.pack('<I',free))
    cursor=heap
    def allocation(uc,address,size,unused):
        nonlocal cursor
        sp=uc.reg_read(UC_X86_REG_ESP);size=struct.unpack('<I',uc.mem_read(sp+4,4))[0]
        result=cursor;cursor+=(size+15)&~15
        if cursor>=heap+0x1000000:raise ValueError('Oracle arena exhausted')
        uc.reg_write(UC_X86_REG_EAX,result)
    u.hook_add(UC_HOOK_CODE,allocation,begin=alloc,end=alloc)
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_animation_open.argtypes=[c.POINTER(Animation),c.c_void_p,c.c_size_t]
    lib.messiah_animation_sequence_open.argtypes=[c.POINTER(Sequence),c.POINTER(Animation),c.c_size_t]
    lib.messiah_animation_sequence_track.argtypes=[c.POINTER(Sequence),c.c_uint32,c.POINTER(Track)]
    lib.messiah_animation_sequence_sample.argtypes=[c.POINTER(Sequence),c.c_uint32,c.c_uint32,c.POINTER(c.c_float)]
    idx=(folder/'anim.idx').read_bytes();data=(folder/'anim.dta').read_bytes();groups={}
    for n in range(0,len(idx),128):
        off,size=struct.unpack_from('<II',idx,n+120);b=data[off:off+size]
        groups.setdefault(struct.unpack_from('<H',b,8)[0],[]).append(b)
    rng=random.Random(440700);cases=[]
    for group in groups.values():
        for n in range(len(group)):
            cases.append([group[n],group[(n+1)%len(group)]])
    real=len(cases)
    for n in range(256):
        samples=rng.randrange(0,8);parts=[]
        for j in range(2+n%3):
            tracks=rng.randrange(0,10);offset=12+tracks*12
            b=bytearray(struct.pack('<HHIHH',rng.randrange(65536),tracks,rng.getrandbits(32),samples,0))
            values=bytearray()
            for t in range(tracks):
                b.extend(struct.pack('<HhhhI',rng.randrange(65536),*(rng.randrange(-32768,32768) for _ in range(3)),offset+len(values)))
                values.extend(struct.pack('<'+'h'*(samples*4),*(rng.randrange(-32768,32768) for _ in range(samples*4))))
            parts.append(bytes(b+values))
        cases.append(parts)
    track_checks=sample_checks=0
    for packed_parts in cases:
        cursor=heap;source=base;ptrs=[];buffers=[];parts=(Animation*len(packed_parts))()
        for i,b in enumerate(packed_parts):
            buffers.append(c.create_string_buffer(b));assert not lib.messiah_animation_open(c.byref(parts[i]),buffers[-1],len(b))
            field0,tracks,field4,samples,_=struct.unpack_from('<HHIHH',b)
            header=struct.pack('<HHIHH',field0,tracks,field4,samples,0);records=bytearray();values=bytearray()
            for t in range(tracks):
                ident,x,y,z,off=struct.unpack_from('<HhhhI',b,12+t*12)
                records.extend(struct.pack('<H2x3fI',ident,*(v*c.c_float(.1).value for v in (x,y,z)),source+12+tracks*20+len(values)))
                ints=struct.unpack_from('<'+'h'*(samples*4),b,off)
                values.extend(struct.pack('<'+'f'*len(ints),*(v*2**-14 for v in ints)))
            block=header+records+values;u.mem_write(source,bytes(block));ptrs.append(source);source+=(len(block)+15)&~15
        seq=Sequence();assert not lib.messiah_animation_sequence_open(c.byref(seq),parts,len(parts))
        result=ptrs[0]
        for second in ptrs[1:]:
            u.mem_write(stack,struct.pack('<III',stop,result,second));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x440700,stop,count=10000000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            result=u.reg_read(UC_X86_REG_EAX)
        assert bytes(u.mem_read(result,10))==struct.pack('<HHIH',seq.field0,seq.track_count,seq.field4,seq.sample_count)
        for t in range(seq.track_count):
            expected=bytes(u.mem_read(result+12+t*20,20));track=Track()
            assert not lib.messiah_animation_sequence_track(c.byref(seq),t,c.byref(track))
            assert track.id==struct.unpack_from('<H',expected)[0] and bytes(track)[4:16]==expected[4:16]
            track_checks+=1;ptr=struct.unpack_from('<I',expected,16)[0]
            values=bytes(u.mem_read(ptr,seq.sample_count*16))
            for s in range(seq.sample_count):
                q=(c.c_float*4)();assert not lib.messiah_animation_sequence_sample(c.byref(seq),t,s,q)
                assert bytes(q)==values[s*16:s*16+16];sample_checks+=1
    return dict(result='PASS',real_pairs=real,synthetic_sequences=len(cases)-real,tracks=track_checks,samples=sample_checks,
        scope='Original full 440700 with allocator/free replacement. Concatenation only; no action selection/playback proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('folder',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.folder,a.library),indent=2))
