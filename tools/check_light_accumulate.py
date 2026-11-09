"""Compare all original4ce500 light accumulation branches without replacement hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_project import Projection
class Light(c.Structure):
    _fields_=[('flags',c.c_uint32),('color',c.c_float*3),('projected',Projection),
              ('radius',c.c_float),('radius_squared',c.c_float),('inverse_squared',c.c_float),
              ('planes',(c.c_float*4)*2),('extent',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    for a,value in [(0x814ab8,0),(0x814abc,1),(0x814ac4,1),(0x814ac8,0),(0x814acc,0),(0x814ad8,1)]:assert struct.unpack('<f',u.mem_read(a,4))[0]==value
    base=0x10000000;u.mem_map(base,65536);records=base+4096;stack=base+32768;stop=stack+4096
    u.mem_write(stop,b'\xdb\xe3');branches={a:0 for a in [0x4ce605,0x4ce617,0x4ce650,0x4ce6f9,0x4ce730,0x4ce800,0x4ce830]}
    def observe(uc,address,size,unused):
        if address in branches:branches[address]+=1
    u.hook_add(UC_HOOK_CODE,observe)
    fn=c.CDLL(str(library.resolve())).messiah_light_accumulate
    accum=(c.c_float*3)*2
    fn.argtypes=[c.POINTER(Light),c.c_size_t,c.POINTER(Projection),c.c_size_t,c.POINTER(c.c_float*3)]
    rng=random.Random(0x4ce500)
    for case in range(8192):
        count=rng.randrange(17);lights=(Light*count)();point=Projection()
        for i in range(3):point.position[i]=rng.uniform(-10,10)
        for i in range(2):point.screen[i]=rng.uniform(-10,10)
        initial=rng.randbytes(64);pointdata=bytearray(initial)
        pointdata[:12]=bytes(point.position);pointdata[40:48]=bytes(point.screen)
        output=accum();c.memmove(c.byref(output),initial[12:24]+initial[28:40],24)
        for i,l in enumerate(lights):
            l.flags=rng.choice([0,1,2,3,8,10,16,18,24,25,26,27])
            for j in range(3):l.color[j]=rng.uniform(-100,300);l.projected.position[j]=rng.uniform(-10,10)
            for j in range(2):l.projected.screen[j]=rng.uniform(-10,10)
            l.projected.scale=rng.uniform(-2,2);l.radius=rng.uniform(1,30)
            l.radius_squared=l.radius*l.radius;l.inverse_squared=1/l.radius_squared;l.extent=rng.uniform(1,30)
            for p in range(2):
                for j in range(4):l.planes[p][j]=rng.uniform(-5,5)
            data=bytearray(512);struct.pack_into('<I',data,4,l.flags);data[24:36]=bytes(l.color)
            data[0xa4:0xb0]=bytes(l.projected.position);data[0xcc:0xd4]=bytes(l.projected.screen)
            struct.pack_into('<f',data,0xd8,l.projected.scale)
            data[0x164:0x184]=bytes(l.planes);struct.pack_into('<f',data,0x184,l.extent)
            struct.pack_into('<3f',data,0x18c,l.radius,l.radius_squared,l.inverse_squared)
            u.mem_write(records+i*512,bytes(data))
        u.mem_write(0x7feb7c,struct.pack('<16I',*[records+i*512 for i in range(16)]));u.mem_write(base,bytes(pointdata))
        u.mem_write(stack,struct.pack('<4I',stop,base,0,count));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x4ce500,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(lights,count,c.byref(point),count,output)
        result=bytes(u.mem_read(base,64));expected=result[12:24]+result[28:40]
        assert bytes(output)==expected,(case,bytes(output).hex(),expected.hex())
        assert result[:12]==pointdata[:12] and result[24:28]==pointdata[24:28] and result[40:]==pointdata[40:]
    assert all(branches.values()),branches
    return dict(result='PASS',cases=8192,branch_visits={hex(k):v for k,v in branches.items()},scope='Complete original4ce500, observation-only branch hook. All six accumulator floats byte-exact; zero count retains prior bytes. Prepared lights, not selection/spotlight preparation or final clamp.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
