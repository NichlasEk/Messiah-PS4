"""Compare complete original43f120 nearest camera point selection, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_trigger_camera import Controls
class Point(c.Structure):
    _fields_=[('position',c.c_float*3),('next',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;scene=base+4096;table=base+8192;position_ptr=base+16384;stack=base+32768;stop=base+60000
    u.mem_map(base,65536);u.mem_write(stop+16,b'\xdb\xe3');u.mem_write(base+0x1c,struct.pack('<I',scene))
    fn=c.CDLL(str(library.resolve())).messiah_trigger_camera_nearest
    fn.argtypes=[c.POINTER(Point),c.c_size_t,c.c_size_t,c.POINTER(c.c_float),c.POINTER(Controls),c.POINTER(c.c_float),c.c_size_t]
    rng=random.Random(43120);absent=c.c_size_t(-1).value
    for case in range(8192):
        n=case%17;points=(Point*n)();order=list(range(n));rng.shuffle(order);head=order[0] if n else absent
        position=(c.c_float*3)(*[rng.uniform(-20000,20000) for _ in range(3)])
        for k,i in enumerate(order):
            points[i].position[:]=[rng.uniform(-20000,20000) for _ in range(3)]
            points[i].next=order[k+1] if k+1<n else absent
        if case%3==0 and n:
            position[:]=[0,0,0]
            for i in order:points[i].position[:]=[10001,0,0]
            points[head].position[:]=[rng.choice([9999.999,10000,10000.001]),0,0]
            if n>1 and case%2==0:
                points[head].position[:]=[-1,0,0];points[order[1]].position[:]=[1,0,0]
        for i in range(n):u.mem_write(table+i*16,bytes(points[i].position)+struct.pack('<I',0 if points[i].next==absent else table+points[i].next*16))
        u.mem_write(scene+0x64,struct.pack('<I',0 if head==absent else table+head*16));u.mem_write(position_ptr,bytes(position))
        controls=Controls(123,7,case%256,19);target=(c.c_float*3)(7,8,9);u.mem_write(0x7fddd8,bytes(target));u.mem_write(0x7fdda4,bytes([controls.locked]))
        u.mem_write(stack,struct.pack('<III',stop,base,position_ptr));u.emu_start(stop+16,stop+18,count=1);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43f120,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(points,n,head,position,c.byref(controls),target,n)
        assert bytes(target)==bytes(u.mem_read(0x7fddd8,12)),case
        assert controls.locked==u.mem_read(0x7fdda4,1)[0]==1
        assert controls.override==123 and controls.transition==7 and controls.scene_count==19
    return dict(result='PASS',cases=8192,scope='Complete original43f120 no hooks; randomized linked order, empty list, distance threshold and first equal-distance selection; target retention and unconditional camera lock. No camera interpolation or asset loading proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
