"""Compare one live light update with original4ce870 and real template records."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_evaluate import Light
class Runtime(c.Structure):
    _fields_=[('light',Light),('base_position',c.c_float*3),('base_color',c.c_float*4),('base_radius',c.c_float),('factor',c.c_float),('phase',c.c_float),('rotation',c.c_float*12),('remaining',c.c_uint32),('total',c.c_uint32)]
def check(cmp,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);template=base+1024;owner=base+2048;stack=base+32768;stop=stack+4096
    u.mem_write(stop,b'\xdb\xe3');removed=False
    def hook(uc,address,size,unused):
        nonlocal removed
        if address!=0x4cdf00:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,p=struct.unpack('<2I',uc.mem_read(sp,8));assert p==base
        removed=True;uc.reg_write(UC_X86_REG_EAX,0);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_light_update
    fn.argtypes=[c.POINTER(Runtime),c.c_void_p,c.c_size_t,c.c_int,c.POINTER(c.c_uint32),c.POINTER(c.c_int)]
    data=cmp.read_bytes();h=struct.unpack_from('<11I',data);offset=44+h[0]*264+h[1]*516;templates=[data[offset+i*103:offset+(i+1)*103] for i in range(h[2])]
    rng=random.Random(0x4ce870);deletions=inactive=0
    for case in range(4096):
        record=bytearray(templates[case%len(templates)]);r=Runtime();r.light.prepared.flags=struct.unpack_from('<I',record)[0]
        for j in range(3):r.base_position[j]=rng.uniform(-1000,1000);r.light.direction[j]=rng.uniform(-1,1)
        for j in range(4):r.base_color[j]=rng.uniform(1,255)
        r.base_radius=rng.uniform(100,1000);r.factor=struct.unpack_from('<f',record,8)[0];r.phase=rng.uniform(-6,6)
        r.remaining=rng.choice([1,2,100,0xffffffff]);r.total=100;r.light.owner=1
        for j in range(12):r.rotation[j]=rng.uniform(-1,1)
        if case%2:
            for j in range(3):struct.pack_into('<f',record,80+4*j,rng.uniform(-1,1))
        eligible=case%7!=0;inactive+=not eligible;original=bytearray(428)
        struct.pack_into('<I',original,0,owner);struct.pack_into('<I',original,4,r.light.prepared.flags)
        original[0xf0:0xfc]=bytes(r.base_position);original[0xfc:0x10c]=bytes(r.base_color);original[0x11c:0x128]=bytes(r.light.direction)
        original[0x134:0x164]=bytes(r.rotation);struct.pack_into('<f',original,8,r.phase)
        struct.pack_into('<f',original,0x188,r.base_radius);struct.pack_into('<f',original,0x198,r.factor)
        struct.pack_into('<3I',original,0x19c,r.remaining,r.total,template)
        state=(c.c_uint32*3)(*[rng.getrandbits(32) for _ in range(3)])
        u.mem_write(base,bytes(original));u.mem_write(template,bytes(record));u.mem_write(owner+22,bytes([int(eligible),1]));u.mem_write(0x7febbc,struct.pack('<I',base));u.mem_write(0x4f70f4,bytes(state))
        u.mem_write(stack,struct.pack('<I',stop));u.reg_write(UC_X86_REG_ESP,stack);removed=False
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x4ce870,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        expired=c.c_int();source=c.create_string_buffer(bytes(record));assert not fn(c.byref(r),source,103,eligible,state,c.byref(expired)),case
        result=bytes(u.mem_read(base,428))
        for value,at in [(bytes(r.light.position),12),(bytes(r.light.prepared.color),24),(bytes(r.light.direction),0x11c),
                         (struct.pack('<f',r.phase),8),(struct.pack('<4f',r.light.prepared.extent,r.base_radius,r.light.prepared.radius,r.light.prepared.radius_squared),0x184),
                         (struct.pack('<f',r.light.prepared.inverse_squared),0x194),(struct.pack('<I',r.remaining),0x19c)]:
            assert value==result[at:at+len(value)],(case,hex(at),value.hex(),result[at:at+len(value)].hex())
        assert bytes(state)==bytes(u.mem_read(0x4f70f4,12)) and bool(expired.value)==removed
        deletions+=removed
    return dict(result='PASS',cases=4096,templates=len(templates),inactive=inactive,expired=deletions,scope='Original4ce870 single-record list with real4408d0 RNG and467020 transform. Only deletion service hooked. Compared position,color,radius,extent,phase,direction,timer,RNG; native x87 fsin compared to original fsin.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
