"""Original Call126 branch/operand gate; intercept44c2d0 only, separately oracle-checked."""
import argparse,hashlib,json,random,struct,math
from pathlib import Path

def check(exe):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;frame=actor+16384;stack=actor+32768;u.mem_map(actor,65536)
    calls=[]
    def hook(uc,address,size,ctx):
        sp=uc.reg_read(UC_X86_REG_ESP);ret,owner,x,y,z=struct.unpack('<IIfff',uc.mem_read(sp,20))
        calls.append((owner,x,y,z));uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=0x44c2d0,end=0x44c2d0)
    rng=random.Random(126);active=0
    for case in range(4096):
        bits=([0,0x80000000,0x38d1b716,0x38d1b717,0x38d1b718,0xb8d1b717,0xb8d1b718,0x7fc00000][case] if case<8 else rng.getrandbits(32))
        z=struct.unpack('<f',struct.pack('<I',bits))[0]
        u.mem_write(actor+0x1b4,struct.pack('<I',bits));u.mem_write(frame+8,struct.pack('<I',actor))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,frame);calls.clear()
        u.emu_start(0x4561e0,0x45ea56,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        wanted=abs(z)>0.0001
        assert len(calls)==int(wanted),(case,hex(bits))
        if wanted:
            assert calls[0]==(actor,0.,0.,-z),(case,calls)
            active+=1
    return dict(result='PASS',cases=4096,adjustments=active,scope='Full4561e0/450120 branch, including zero, threshold adjacent float values, NaN and infinity.44c2d0 intercepted; no collision/cache proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);print(json.dumps(check(p.parse_args().exe),indent=2))
