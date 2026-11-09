"""Original44c2d0 offset/position stages; only collision42a270 is replaced by scripted outcomes."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;stack=actor+32768;stop=actor+60000;u.mem_map(actor,65536)
    vec=c.c_float*3;mat=c.c_float*12
    callback_type=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_uint32))
    fn=c.CDLL(str(library.resolve())).messiah_pose_offset_change
    fn.argtypes=[c.POINTER(c.c_float)]*6+[callback_type,c.c_void_p]
    captured=[];native=[]
    def hook(uc,address,size,ctx):
        sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<14I',uc.mem_read(sp,56))
        captured.append((bytes(uc.mem_read(args[3],12)),bytes(uc.mem_read(args[4],12))))
        assert args[7]==3 and args[9]&255==1
        uc.mem_write(args[1],bytes(response));uc.mem_write(args[10],struct.pack('<I',contacts))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,args[0])
    u.hook_add(UC_HOOK_CODE,hook,begin=0x42a270,end=0x42a270)
    @callback_type
    def collide(ctx,start,end,out,count):
        native.append((c.string_at(start,12),c.string_at(end,12)))
        c.memmove(out,response,12);count[0]=contacts;return 0
    rng=random.Random(0x44c2d0)
    for case in range(8192):
        offset=vec(*(rng.uniform(-100,100) for _ in range(3)))
        previous=vec(*(rng.uniform(-10000,10000) for _ in range(3)))
        current=vec(*(rng.uniform(-10000,10000) for _ in range(3)))
        delta=vec(*(rng.uniform(-100,100) for _ in range(3)))
        if case%3==0:delta=vec(0,0,-offset[2])
        pm=mat(*(rng.uniform(-2,2) for _ in range(12)));cm=mat(*(rng.uniform(-2,2) for _ in range(12)))
        response=vec(*(rng.uniform(-10000,10000) for _ in range(3)));contacts=case%4
        u.mem_write(actor,bytes(0x280));u.mem_write(actor+0x1ac,bytes(offset))
        u.mem_write(actor+0x30,bytes(previous));u.mem_write(actor+0x18,bytes(current))
        u.mem_write(actor+0xa8,bytes(pm));u.mem_write(actor+0x78,bytes(cm))
        u.mem_write(stack,struct.pack('<II',stop,actor)+bytes(delta))
        u.reg_write(UC_X86_REG_ESP,stack);captured.clear();native.clear()
        u.emu_start(0x44c2d0,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop and len(captured)==1
        assert not fn(offset,previous,current,delta,pm,cm,collide,None)
        assert native==captured,case
        for address,value in [(0x1ac,offset),(0x30,previous),(0x18,current)]:
            assert bytes(value)==bytes(u.mem_read(actor+address,12)),(case,hex(address))
    return dict(result='PASS',cases=8192,scope='Full44c2d0 including467020, collision42a270 replaced with scripted hit/miss responses; exact endpoints, offsets and both position slots. Not real scene/cache or complete Call126 integration.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
