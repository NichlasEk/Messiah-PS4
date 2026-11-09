"""Original residual camera rotation, including mode gates and sticky factor."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EDX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);camera=base;actor=base+4096;player=base+8192;stack=base+32768
    u.mem_write(0x715398,struct.pack('<I',player))
    fn=c.CDLL(str(library.resolve())).messiah_camera_orbit
    fn.argtypes=[c.c_void_p,c.c_uint32,c.c_float,c.c_uint8,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4bfbd5);counts=[0,0,0]
    for case in range(4096):
        pos=struct.pack('<3f',*(rng.uniform(-10000,10000) for _ in range(3)))
        desired=struct.pack('<3f',*(rng.uniform(-10000,10000) for _ in range(3)))
        angles=struct.pack('<3f',*(rng.uniform(-8192,8192) for _ in range(3)))
        if case%8==0:angles=bytes(12)
        if case%8==1:angles=bytes(8)+angles[8:]
        if case%8==2:angles=bytes(4)+angles[4:8]+bytes(4)
        factor=struct.pack('<f',rng.uniform(-100,100));response=rng.uniform(-100,100)
        flags=0x20000 if case%2 else 0
        gates=[case%17==0,case%19==0,case%23==0];bypass=any(gates)
        u.mem_write(actor+0x18,pos);u.mem_write(camera+0x4c,desired)
        u.mem_write(player+8,struct.pack('<I',flags));u.mem_write(0x7fdde8,angles);u.mem_write(0x7fdd88,factor)
        u.mem_write(0x7fdde4,struct.pack('<f',response))
        for addr,gate in zip((0x7fddb8,0x7fddb4,0x7fddb0),gates):u.mem_write(addr,bytes([gate]))
        for reg,val in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,camera),(UC_X86_REG_EBX,actor),(UC_X86_REG_EDX,int(gates[0]))]:u.reg_write(reg,val)
        u.emu_start(0x4bfbd5,0x4bfbdd,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x4bfbdd
        orbit=c.create_string_buffer(angles+factor,16);out=c.create_string_buffer(desired,12)
        assert fn(c.create_string_buffer(pos),flags,response,bypass,orbit,out)==0
        expected=bytes(u.mem_read(0x7fdde8,12))+bytes(u.mem_read(0x7fdd88,4))
        assert orbit.raw==expected,('orbit',case,struct.unpack('<4f',orbit.raw),struct.unpack('<4f',expected))
        assert out.raw==bytes(u.mem_read(camera+0x4c,12)),('position',case)
        counts[0 if bypass else 1 if angles==bytes(12) else 2]+=1
    orbit=c.create_string_buffer(struct.pack('<4f',1,2,3,4),16);saved=orbit.raw
    out=c.create_string_buffer(bytes([0x5a])*12,12);before=out.raw
    assert fn(None,0,0,0,orbit,out)==-1 and orbit.raw==saved and out.raw==before
    assert fn(None,0,float('nan'),1,orbit,out)==0 and orbit.raw==saved and out.raw==before
    assert fn(c.create_string_buffer(bytes(12)),0,float('nan'),0,orbit,out)==-1 and orbit.raw==saved and out.raw==before
    return dict(result='PASS',cases=4096,bypass_zero_active=counts,scope='Original4bfbd5 to4bfbdd with complete rotation/transform helpers, no hooks. Exact residual angles, sticky factor and desired position. Gates, zero axes, both player flag paths, pitch clamps. Excludes debug movement and445000 player selection.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
