"""Verify frame selection and root-motion arithmetic blocks inside4699e0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_animation import Animation,Track
from check_animation_sequence import Sequence
class Frame(c.Structure):
    _fields_=[('packed_frame',c.c_uint32),('row',c.c_uint32),('fraction',c.c_float),('root',c.c_float*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);mapped=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(mapped)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,mapped)
    base=0x10000000;u.mem_map(base,0x10000);instance=base;dcr=base+1024;anim=base+2048;stack=base+0x8000;stop=stack+4096
    lib=c.CDLL(str(library.resolve()));lib.messiah_animation_open.argtypes=[c.POINTER(Animation),c.c_void_p,c.c_size_t]
    lib.messiah_animation_sequence_open.argtypes=[c.POINTER(Sequence),c.POINTER(Animation),c.c_size_t]
    lib.messiah_animation_sequence_track.argtypes=[c.POINTER(Sequence),c.c_uint32,c.POINTER(Track)]
    lib.messiah_pose_frame.argtypes=[c.POINTER(Sequence),c.c_uint32,c.POINTER(Frame)]
    rng=random.Random(4699);cases=clamped=last=0
    for n in range(2048):
        rows=3;duration=2+n%2;data=bytearray(12+rows*12+8)
        struct.pack_into('<HHIHH',data,0,duration,rows,0,1,0)
        for i in range(rows):struct.pack_into('<H3hI',data,12+i*12,i,*[rng.randrange(-32768,32768) for _ in range(3)],12+rows*12)
        buf=c.create_string_buffer(bytes(data));part=Animation();seq=Sequence()
        assert not lib.messiah_animation_open(c.byref(part),buf,len(data))
        assert not lib.messiah_animation_sequence_open(c.byref(seq),c.byref(part),1)
        u.mem_write(instance,b'\0'*1024);u.mem_write(instance+8,struct.pack('<II',dcr,anim));u.mem_write(dcr+32,struct.pack('<I',dcr+40))
        u.mem_write(anim,struct.pack('<HHIHH',duration,rows,0,1,0))
        for i in range(rows):
            track=Track();assert not lib.messiah_animation_sequence_track(c.byref(seq),i,c.byref(track))
            u.mem_write(anim+12+i*20,struct.pack('<I3fI',track.id,*track.values,base+4096+i*16))
        packed=((n%5)<<16)|(rng.randrange(65536) if n%7 else 0)
        u.mem_write(instance+0x34,struct.pack('<I',packed));u.mem_write(stack,struct.pack('<II',stop,instance));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4699e0,0x469a85,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x469a85
        sp=u.reg_read(UC_X86_REG_ESP);u.mem_write(sp+0x104,struct.pack('<I',anim))
        u.emu_start(0x46a1e0,0x46a2d8,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x46a2d8
        out=Frame();assert not lib.messiah_pose_frame(c.byref(seq),packed,c.byref(out))
        assert struct.pack('<I',out.packed_frame)==bytes(u.mem_read(instance+0x34,4))
        assert struct.pack('<3f',*out.root)==bytes(u.mem_read(sp+0x50,12)),(n,list(out.root),struct.unpack('<3f',u.mem_read(sp+0x50,12)))
        assert out.row==min(packed>>16,duration-1)
        clamped+=(packed>>16)>=duration;last+=out.row==duration-1;cases+=1
    return dict(result='PASS',cases=cases,clamped=clamped,last_frame=last,scope='Original4699e0..469a85 frame-selection block and46a1e0..46a2d8 root-translation block, no hooks. Native sequence decoding supplies source values. Not whole4699e0 or complete poses; single-row original overread deliberately unsupported.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
