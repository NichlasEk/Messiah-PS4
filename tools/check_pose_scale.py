"""Verify original model-resource scale copy and pose height ratio blocks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_animation_sequence import Sequence
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);model=base+4096;anim=base+8192;header=base+12288;stack=base+32768
    def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
    put(base+8,'III',model,anim,0)
    lib=c.CDLL(str(library.resolve()));lib.messiah_pose_animation_scale.argtypes=[c.c_float,c.POINTER(Sequence),c.POINTER(c.c_float)]
    rng=random.Random(0x46d710)
    for case in range(8192):
        mh=c.c_float(rng.uniform(-1e8,1e8)).value;ah=c.c_float(rng.choice([-1,1])*10**rng.uniform(-4,8)).value
        put(model+8,'f',mh);put(anim+4,'f',ah);u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46d6dc,0x46d734,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x46d734
        ratio=struct.unpack('<d',u.mem_read(stack+0x48,8))[0];expected=struct.pack('<f',ratio)
        seq=Sequence();seq.field4=struct.unpack('<I',struct.pack('<f',ah))[0];out=c.c_float()
        assert not lib.messiah_pose_animation_scale(mh,c.byref(seq),c.byref(out))
        assert bytes(out)==expected,(case,mh,ah,out.value,ratio)
        resource=rng.getrandbits(32);put(header+0x30,'I',resource);put(header+0x104,'I',rng.getrandbits(32))
        u.reg_write(UC_X86_REG_EBX,header);u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EAX,1)
        u.emu_start(0x442327,0x44236d,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x44236d
        assert struct.unpack('<I',u.mem_read(stack+0xf6,4))[0]==resource
    return dict(result='PASS',cases=8192,scope='Original46d6dc..46d734 no hooks, double-spilled height ratio rounded tofloat matches native;442327 resource-scale bits copied from header30 to optionsEE. Near-zero diagnostic path excluded; native rejects it.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
