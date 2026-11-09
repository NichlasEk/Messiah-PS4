"""Compare original47de80 load controller with explicit streaming/resource services."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scn import Initial
Advance=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(Initial),c.c_int32,c.POINTER(c.c_int32),c.POINTER(c.c_int))
Finish=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(Initial))
class Services(c.Structure):
    _fields_=[('context',c.c_void_p),('advance',Advance),('finish',Finish),('restore',Finish)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768;stop=base+60000;model=base+4096
    read=lambda p:struct.unpack('<I',u.mem_read(p,4))[0]
    original=[];native=[]
    @Advance
    def advance(ctx,state,budget,used,out_ready):
        native.append(('advance',state.contents.entry.enabled,state.contents.loaded,budget));used[0]=work;out_ready[0]=ready;return 0
    @Finish
    def finish(ctx,state):
        native.append(('finish',state.contents.entry.enabled,state.contents.loaded));return 0
    @Finish
    def restore(ctx,state):
        native.append(('restore',state.contents.entry.enabled,state.contents.loaded));state.contents.entry.enabled=restored;return 0
    services=Services(None,advance,finish,restore)
    def hook(uc,address,size,unused):
        if address not in (0x424660,0x41f5b0,0x47d080,0x47e860):return
        sp=uc.reg_read(UC_X86_REG_ESP);value=0;enabled,loaded=bytes(uc.mem_read(base+22,2))
        if address==0x41f5b0:
            assert read(sp+4)==base and read(sp+8)==123
            original.append(('advance',enabled,loaded,c.c_int32(read(sp+12)).value));uc.mem_write(base+23,bytes([ready]));value=work
        elif address==0x47d080:
            assert read(sp+4)==model and read(sp+8)==base+4 and read(sp+12)==123
            original.append(('finish',enabled,loaded))
        elif address==0x47e860:
            original.append(('restore',enabled,loaded));uc.mem_write(base+22,bytes([restored]))
        uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook);u.mem_write(0x4eab18,struct.pack('<I',123))
    fn=c.CDLL(str(library.resolve())).messiah_scn_load;fn.argtypes=[c.POINTER(Initial),c.c_int32,c.POINTER(Services),c.POINTER(c.c_int32)]
    rng=random.Random(0x47de80);completed=0
    for case in range(2048):
        state=Initial();state.entry.enabled=rng.randrange(256);state.loaded=rng.randrange(2)
        ready=rng.randrange(2);restored=rng.randrange(256);budget=rng.randrange(-2147483648,2147483648);work=rng.randrange(-2147483648,2147483648)
        u.mem_write(base,bytes(36));u.mem_write(base+22,bytes([state.entry.enabled,state.loaded]));u.mem_write(base+28,struct.pack('<I',model))
        u.mem_write(stack,struct.pack('<III',stop,base,budget&0xffffffff));u.reg_write(UC_X86_REG_ESP,stack)
        original.clear();native.clear();u.emu_start(0x47de80,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=c.c_int32();assert not fn(c.byref(state),budget,c.byref(services),c.byref(out))
        assert out.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value==work
        assert bytes([state.entry.enabled,state.loaded])==bytes(u.mem_read(base+22,2)) and original==native
        completed+=ready
    # A required finishing service must never be replaced by successful no-op.
    ready=1;before=bytes(state);out.value=123;services.finish=Finish()
    assert fn(c.byref(state),1,c.byref(services),c.byref(out))==-1 and bytes(state)==before and out.value==123
    return dict(result='PASS',cases=2048,completed=completed,scope='Original47de80 control and service ordering; streaming41f5b0, postprocess47d080, restore47e860 and logging hooked. No model streaming or restored world contents verified.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
