"""Verify actor class -> material0x80 and original color-key render-state branches."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);header=base;descriptor=base+4096;device=base+8192;vtable=device+256;stub=device+512;stack=base+32768
    def put(at,fmt,*values):u.mem_write(at,struct.pack('<'+fmt,*values))
    put(device,'I',vtable);put(vtable+0x50,'I',stub);put(0x4fc318,'I',device)
    calls=[]
    def hook(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP);ret,obj,state,value=struct.unpack('<4I',uc.mem_read(sp,16));assert obj==device
        if state==41: calls.append(value)
        else:
            assert state==8
            calls.append(tuple(struct.unpack('<2I',uc.mem_read(value,8))))
        uc.reg_write(UC_X86_REG_EAX,0);uc.reg_write(UC_X86_REG_EIP,ret);uc.reg_write(UC_X86_REG_ESP,sp+16)
    u.hook_add(UC_HOOK_CODE,hook,begin=stub,end=stub)
    lib=c.CDLL(str(library.resolve()));lib.messiah_model_material_flags_from_class.argtypes=[c.c_uint32];lib.messiah_model_material_flags_from_class.restype=c.c_uint16
    lib.messiah_model_color_key_enabled.argtypes=[c.c_uint16,c.c_int]
    rng=random.Random(0x407b47)
    for case in range(8192):
        cls=rng.getrandbits(32);put(header+0x104,'I',cls);put(stack,'32s',bytes(32));u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBX,header)
        u.emu_start(0x442350,0x44236d,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x44236d
        flags=struct.unpack('<H',u.mem_read(stack+0x12,2))[0];assert flags==lib.messiah_model_material_flags_from_class(cls)
        flags=rng.randrange(65536);disabled=rng.choice([0,0,1,-1,2]);cached=case%3
        put(descriptor+6,'H',flags);put(0x5bc0fc,'i',disabled);put(0x4ea9b8,'I',cached)
        for reg,value in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBX,descriptor),(UC_X86_REG_EAX,flags),(UC_X86_REG_ECX,flags),(UC_X86_REG_EDX,flags)]:u.reg_write(reg,value)
        calls.clear();u.emu_start(0x407b47,0x407b9a,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x407b9a
        enabled=lib.messiah_model_color_key_enabled(flags,disabled)
        assert calls==([] if cached==1-enabled else [enabled]),(case,flags,disabled,cached,calls,enabled)
        assert struct.unpack('<I',u.mem_read(0x4ea9b8,4))[0]==1-enabled
    # Original upload sets the texture surface's source-blit key to packed zero.
    frame=base+0x6000;gpu=base+0x5000;put(frame+8,'I',gpu);put(gpu+8,'I',device);put(vtable+0x74,'I',stub)
    calls.clear();u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,frame)
    u.emu_start(0x40bd55,0x40bd8f,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x40bd8f
    assert calls==[(0,0)]
    return dict(result='PASS' ,cases=8192,scope='Original442350..44236d loader selection and407b47..407b9a/407f1c color-key branch; only COM SetRenderState stubbed. Includes cached-state suppression and nonzero disable overrides. Upload40bd55 SetColorKey also captured as source-blit key0. Not whole draw or GPU filtering equivalence.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
