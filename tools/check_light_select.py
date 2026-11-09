"""Compare light owner/range selection against original4ce2d0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_project import Projection
from check_light_accumulate import Light as PreparedLight
class Light(c.Structure):
    _fields_=[('owner',c.c_uint32),('position',c.c_float*3),('radius',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);point=base+4096;context=base+8192;stack=base+32768;stop=stack+4096;records=base+16384
    u.mem_write(stop,b'\xdb\xe3')
    prepared=[];spotlights=[]
    def hook(uc,address,size,unused):
        if address not in (0x421060,0x4cdf90,0x4248f0):return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,a,b=struct.unpack('<3I',uc.mem_read(sp,12))
        if address==0x421060:
            dest,matrix=struct.unpack('<2I',uc.mem_read(sp+12,8))
            assert a==context and matrix==context+0xb0
            index=(b-records-12)//512
            assert b==records+index*512+12 and dest==records+index*512+0xa4
            prepared.append(index)
            return # Observe the call; execute original421060 and467080 unchanged.
        if address==0x4cdf90:
            assert b==context+0xb0;spotlights.append((a-records)//512)
            return # Execute original spotlight preparation too.
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_light_select
    fn.argtypes=[c.POINTER(Light),c.c_size_t,c.c_uint32,c.POINTER(c.c_float),c.c_float,c.c_size_t,c.POINTER(c.c_size_t),c.c_size_t,c.POINTER(c.c_size_t)]
    project=c.CDLL(str(library.resolve())).messiah_light_project
    project.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.POINTER(Projection)]
    spotlight=c.CDLL(str(library.resolve())).messiah_light_spotlight
    spotlight.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(PreparedLight)]
    rng=random.Random(0x4ce2d0);total=0
    for case in range(4096):
        matrix=(c.c_float*12)(*[rng.uniform(-5,5) for _ in range(12)])
        projection=c.c_float(rng.uniform(1,1024)).value
        u.mem_write(context+0xb0,bytes(matrix));u.mem_write(context+0xa8,struct.pack('<f',projection))
        count=rng.randrange(17);lights=(Light*count)();flags=[];directions=[];extents=[]
        owner=rng.randrange(4);radius=c.c_float(rng.choice([0,10,-10,rng.uniform(0,500)])).value
        xyz=(c.c_float*3)(*[rng.uniform(-1000,1000) for _ in range(3)])
        if case%4==0:xyz=(c.c_float*3)(0,0,0);radius=0
        for i,light in enumerate(lights):
            light.owner=rng.randrange(4);light.radius=rng.choice([0,10,-10,rng.uniform(0,1500)])
            for j in range(3):light.position[j]=xyz[j]+rng.uniform(-1000,1000)
            if case%4==0:
                light.radius=10;light.position[:]=[rng.choice([0,9,10,11,-10]),0,0]
            direction=(c.c_float*3)(*[rng.uniform(-1,1) for _ in range(3)])
            extent=c.c_float(rng.uniform(1,100)).value;directions.append(direction);extents.append(extent)
            flag=rng.choice([0,8,16,24]);flags.append(flag)
            record=bytearray(512);struct.pack_into('<2I',record,0,light.owner,flag)
            record[0x11c:0x128]=bytes(direction);struct.pack_into('<f',record,0x184,extent)
            record[12:24]=bytes(light.position);struct.pack_into('<f',record,0x18c,light.radius)
            struct.pack_into('<I',record,0x1a8,records+(i+1)*512 if i+1<count else 0)
            u.mem_write(records+i*512,bytes(record))
        u.mem_write(0x7febbc,struct.pack('<I',records if count else 0));u.mem_write(point,bytes(xyz))
        u.mem_write(stack,struct.pack('<4If',stop,context,owner,point,radius))
        prepared.clear();spotlights.clear();u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x4ce2d0,stop,count=10000)
        n=u.reg_read(UC_X86_REG_EAX)
        expected=[(x-records)//512 for x in struct.unpack('<'+'I'*n,u.mem_read(0x7feb7c,n*4))] if n else []
        out=(c.c_size_t*16)();selected=c.c_size_t()
        assert not fn(lights,count,owner,xyz,radius,count,out,16,c.byref(selected))
        assert list(out[:selected.value])==expected,(case,list(out[:selected.value]),expected)
        assert prepared==expected and spotlights==[i for i in expected if flags[i]&16]
        for i in expected:
            native=Projection()
            assert not project(lights[i].position,matrix,projection,c.byref(native))
            result=bytes(u.mem_read(records+i*512+0xa4,56))
            assert bytes(native)==result[:12]+result[40:48]+result[52:56],(case,i)
            if flags[i]&16:
                prepared_light=PreparedLight(projected=native,extent=extents[i])
                assert not spotlight(directions[i],matrix,c.byref(prepared_light))
                assert bytes(prepared_light.planes)==bytes(u.mem_read(records+i*512+0x164,32)),(case,i)
        total+=n
    return dict(result='PASS',cases=4096,selected=total,scope='Original4ce2d0 owner/range/order and preparation dispatch. Real projection421060/467080 compared too. Real spotlight4cdf90/467020 compared. Only log4248f0 stubbed; no light accumulation tested.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
