"""Compare native particle identity fields against original copy/publication stage."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);args=base+4096;actor=base+8192;stack=base+32768;allocator=base+49152;source=base+16384;copied=base+20480
    u.mem_write(0x4fdb50,bytes(4));u.mem_write(0x4fda64,struct.pack('<I',allocator))
    allocations=[]
    def allocate(uc,address,size,unused):
        if address!=allocator:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<2I',uc.mem_read(sp,8));assert n<=64
        allocations.append(n);uc.reg_write(UC_X86_REG_EAX,copied);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,allocate)
    class Identity(c.Structure):_fields_=[('scene',c.c_uint32),('owner',c.c_uint32),('transform',c.c_uint32),('previous',c.c_uint32),('script_variables',c.c_uint32),('override_value',c.c_int32),('group',c.c_uint16),('mode',c.c_uint8)]
    fn=c.CDLL(str(library.resolve())).messiah_particle_init_identity;fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Identity)]
    rng=random.Random(43136)
    for case in range(4096):
        data=bytearray(rng.randbytes(516));count=rng.randrange(9)
        struct.pack_into('<H',data,0x17c,count);struct.pack_into('<I',data,0x180,source)
        owner=actor if case%2 else 0;scene=rng.getrandbits(32);transform=rng.getrandbits(32);previous=rng.getrandbits(32)
        override=rng.choice([-1,-32768,0,1,32767]);group=rng.randrange(65536);mode=rng.randrange(256)
        u.mem_write(0x5c1e30,bytes(data));u.mem_write(0x5c1e2c,struct.pack('<I',previous))
        u.mem_write(source,rng.randbytes(64));u.mem_write(copied,bytes(64))
        u.mem_write(args+0x14,struct.pack('<3I',transform,owner,override&0xffffffff))
        u.mem_write(args+0x24,struct.pack('<2I',group,mode));u.mem_write(actor+0x234,struct.pack('<I',scene))
        u.mem_write(stack+0xd4,struct.pack('<I',scene));u.mem_write(stack+0xdc,bytes(4))
        for reg,value in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBX,args),(UC_X86_REG_EBP,base),(UC_X86_REG_ESI,0x5c1e30)]:u.reg_write(reg,value)
        allocations.clear();u.emu_start(0x43b136,0x43b242,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==0x43b242 and allocations==([] if override==-1 else [count*8])
        identity=Identity(scene,owner,transform,previous,copied,override,group,mode);out=c.create_string_buffer(bytes(data))
        assert not fn(out,516,c.byref(identity)) and out.raw[:516]==bytes(u.mem_read(base,516)),case
        assert struct.unpack('<I',u.mem_read(0x5c1e2c,4))[0]==base
        if override!=-1:assert bytes(u.mem_read(copied,count*8))==bytes(u.mem_read(source,count*8))
    return dict(result='PASS',cases=4096,scope='Original43b136..43b242 with allocator substitution and profiling disabled; whole516-byte record, owner/fallback scene, mode/group, list link, enabled/disabled script binding. Tokens remain opaque; no native constructor orchestration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
