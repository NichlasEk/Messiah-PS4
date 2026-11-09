"""Check original461aa2..461aea model transform selection with full4670e0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);actor=base;instance=base+4096;action=base+8192;stack=base+32768
    u.mem_write(actor+16,struct.pack('<I',instance))
    lib=c.CDLL(str(library.resolve()));lib.messiah_pose_action_transform.argtypes=[c.c_uint16,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float)]
    rng=random.Random(0x461aa2);direct=0
    for i in range(8192):
        absent=i%7==0;gate=0 if i%3==0 or absent else rng.randrange(1,65536)
        orientation=(c.c_float*12)(*[rng.uniform(-100,100) for _ in range(12)])
        rotation=(c.c_float*12)(*[rng.uniform(-10,10) for _ in range(12)])
        output=(c.c_float*12)()
        u.mem_write(actor+0x78,bytes(orientation));u.mem_write(actor+0xd8,bytes(rotation))
        u.mem_write(actor+0x160,struct.pack('<I',0 if absent else action));u.mem_write(action+6,struct.pack('<H',gate))
        u.reg_write(UC_X86_REG_EBX,actor);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x461aa2,0x461aea,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x461aea
        pointer=struct.unpack('<I',u.mem_read(instance+0x4c,4))[0]
        assert pointer==actor+(0x108 if gate else 0x78)
        assert not lib.messiah_pose_action_transform(gate,orientation,rotation,output)
        assert bytes(output)==bytes(u.mem_read(pointer,48)),i
        assert bytes(orientation)==bytes(u.mem_read(actor+0x78,48)) and bytes(rotation)==bytes(u.mem_read(actor+0xd8,48))
        direct+=not gate
    return dict(result='PASS',cases=8192,direct=direct,scope='Original461aa2..461aea and4670e0 no hooks. Missing action/zero gate selects orientation, nonzero gate composes stored rotation. Matrix bytes and unchanged inputs verified. No rotation initialization, actor movement/collision or scheduler claim.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
