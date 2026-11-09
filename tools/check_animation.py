"""Compare native animation decoding to original 469832..469997 on the local archive.
Only the original allocator is replaced; no game data is emitted.
"""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct

class Archive(c.Structure):
    _fields_=[('index',c.c_void_p),('data',c.c_void_p),('index_size',c.c_size_t),('data_size',c.c_size_t)]
class Animation(c.Structure):
    _fields_=[('data',c.c_void_p),('size',c.c_size_t),('field0',c.c_uint16),('track_count',c.c_uint16),('sample_count',c.c_uint16),('field4',c.c_uint32)]
class Track(c.Structure):
    _fields_=[('id',c.c_uint16),('values',c.c_float*3)]

def check(exe, folder, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EAX, UC_X86_REG_EIP
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw); image=pe.get_memory_mapped_image(); uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    src=0x10000000;dst=0x11000000;stack=0x12008000;alloc=0x12000000
    uc.mem_map(src,0x1000000);uc.mem_map(dst,0x1000000);uc.mem_map(alloc,65536)
    uc.mem_write(0x5d31c0,struct.pack('<I',alloc));uc.mem_write(alloc,b'\xc3')
    def allocation(u,address,size,unused):
        sp=u.reg_read(UC_X86_REG_ESP)
        requested=struct.unpack('<I',u.mem_read(sp+4,4))[0]
        if requested>0x1000000:raise ValueError('Allocation exceeds oracle arena')
        u.reg_write(UC_X86_REG_EAX,dst)
    uc.hook_add(UC_HOOK_CODE,allocation,begin=alloc,end=alloc)
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_animation_archive_open.argtypes=[c.POINTER(Archive),c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t]
    lib.messiah_animation_find.argtypes=[c.POINTER(Archive),c.c_char_p,c.POINTER(Animation)]
    lib.messiah_animation_track.argtypes=[c.POINTER(Animation),c.c_uint32,c.POINTER(Track)]
    lib.messiah_animation_sample.argtypes=[c.POINTER(Animation),c.c_uint32,c.c_uint32,c.POINTER(c.c_float)]
    idx=(folder/'anim.idx').read_bytes();data=(folder/'anim.dta').read_bytes()
    ib=c.create_string_buffer(idx);db=c.create_string_buffer(data);archive=Archive()
    assert lib.messiah_animation_archive_open(c.byref(archive),ib,len(idx),db,len(data))==0
    tracks=samples=assets=0
    for n in range(0,len(idx),128):
        name=idx[n:n+120].split(b'\0')[0];off,length=struct.unpack_from('<II',idx,n+120)
        packed=data[off:off+length];a=Animation()
        assert lib.messiah_animation_find(c.byref(archive),name,c.byref(a))==0
        uc.mem_write(src,packed);uc.reg_write(UC_X86_REG_ESP,stack);uc.reg_write(UC_X86_REG_EBP,src)
        uc.emu_start(0x469832,0x469997,count=10000000)
        assert uc.reg_read(UC_X86_REG_EIP)==0x469997, 'Original instruction bound'
        header=bytes(uc.mem_read(dst,10))
        assert header==struct.pack('<HHIH',a.field0,a.track_count,a.field4,a.sample_count)
        expanded=bytes(uc.mem_read(dst+12,a.track_count*20))
        for t in range(a.track_count):
            track=Track();assert lib.messiah_animation_track(c.byref(a),t,c.byref(track))==0
            record=expanded[t*20:(t+1)*20]
            assert track.id==struct.unpack_from('<H',record)[0]
            assert bytes(track)[4:16]==record[4:16]
            pointer=struct.unpack_from('<I',record,16)[0]
            values=bytes(uc.mem_read(pointer,a.sample_count*16))
            for s in range(a.sample_count):
                q=(c.c_float*4)();assert lib.messiah_animation_sample(c.byref(a),t,s,q)==0
                assert bytes(q)==values[s*16:s*16+16]
                samples+=1
            tracks+=1
        assets+=1
    return dict(result='PASS',assets=assets,tracks=tracks,samples=samples,
                scope='All archive entries, original unpacker, bitwise float comparison. No playback or skinning proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path);p.add_argument('folder',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.folder,a.library),indent=2))
