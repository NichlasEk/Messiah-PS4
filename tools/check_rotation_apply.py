"""Full original pending rotation stage, including matrix/trig and player camera, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;stack=actor+32768;u.mem_map(actor,65536)
    fn=c.CDLL(str(library.resolve())).messiah_pose_apply_rotation
    fn.argtypes=[c.c_uint8,c.POINTER(c.c_uint16),c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_uint8,c.POINTER(c.c_float)]
    rng=random.Random(4618);special=player_count=0
    for case in range(8192):
        kind=rng.choice([0,0x10,0x20,0x30]);flags=c.c_uint16(rng.getrandbits(16));player=case%2
        angles=(c.c_float*3)(*[rng.choice([0,-0.,1024,-1024,rng.uniform(-4096,4096)]) for _ in range(3)])
        if case%11==0:angles[:]=[0,-0.,0]
        orientation=(c.c_float*12)(*[rng.uniform(-2,2) for _ in range(12)])
        alternate=(c.c_float*12)(*[rng.uniform(-2,2) for _ in range(12)])
        camera=(c.c_float*3)(*[rng.uniform(-4096,4096) for _ in range(3)])
        u.mem_write(actor+0x60,bytes(angles));u.mem_write(actor+0x78,bytes(orientation));u.mem_write(actor+0x108,bytes(alternate))
        u.mem_write(actor+0x186,struct.pack('<H',flags.value));u.mem_write(actor+0x18d,bytes([kind]))
        u.mem_write(0x715398,struct.pack('<I',actor if player else 0));u.mem_write(0x7fdde8,bytes(camera));u.reg_write(UC_X86_REG_EBX,actor);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4618b7,0x461a7b,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x461a7b
        assert not fn(kind,c.byref(flags),angles,orientation,alternate,player,camera if player else None)
        for offset,obj in [(0x60,angles),(0x78,orientation),(0x108,alternate)]:
            assert bytes(obj)==bytes(u.mem_read(actor+offset,c.sizeof(obj))),(case,hex(offset))
        assert flags.value==struct.unpack('<H',u.mem_read(actor+0x186,2))[0],case
        assert bytes(camera)==bytes(u.mem_read(0x7fdde8,12)),case
        special+=bool(kind&0x20);player_count+=player
    return dict(result='PASS',cases=8192,special_type_cases=special,player_cases=player_count,scope='Full4618b7..461a7b including420c40/420220 and462183/462ccf/462d05, no hooks. Exact matrices, flags, preserved orientation translation, zero skip, camera subtraction and cleared delta. No full actor tick or rendered camera proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
