"""Compare original object/action eligibility branch without substituting calls."""
import argparse, ctypes as c, hashlib, json, struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,65536);actor=base+4096;action=base+8192;obj=base+12288;stack=base+32768
    u.mem_write(base+8,struct.pack('<I',actor));u.mem_write(actor+0x25c,struct.pack('<I',action))
    # Stop at the geometry entry; no original instruction/call is replaced.
    u.hook_add(UC_HOOK_CODE,lambda uc,a,s,c:uc.emu_stop(),begin=0x4b7560,end=0x4b7560)
    fn=c.CDLL(str(library.resolve())).messiah_scn_object_eligible
    fn.argtypes=[c.c_uint32,c.c_int32];fn.restype=c.c_int
    masks=[4,0x40,0x80,0x100,0x400,0x1000,0x4000,0x8000,0x100000]
    accepted=0
    for case in range(8192):
        category=case//512
        flags=sum(bit for i,bit in enumerate(masks) if case&(1<<i))
        flags|=0x800 # Registered but ungated flag, should not exclude.
        u.mem_write(obj+204,struct.pack('<I',flags));u.mem_write(action+2,bytes([category]))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBX,base);u.reg_write(UC_X86_REG_ECX,obj)
        u.emu_start(0x4b7134,0x4b719b,count=1000)
        pc=u.reg_read(UC_X86_REG_EIP);assert pc in (0x4b719b,0x4b7560)
        result=fn(flags,category);assert result==int(pc==0x4b7560),(case,flags,category,pc,result)
        accepted+=result
    assert fn(0x800,-1)==1 and fn(0x400,-1)==-4 and fn(0x10400,-1)==-4
    assert fn(0x104000,-1)==0 and fn(0,256)==-1
    return dict(cases=8192,accepted=accepted,status='pass',scope='original4b7134 action/flag gate; geometry and interaction effects excluded')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args()
    print(json.dumps(check(a.exe,a.library),sort_keys=True))
