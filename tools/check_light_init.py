"""Verify original light construction using real CMP templates and rotation math."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_update import Runtime

def check(cmp,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);template=base+1024;point=base+2048;colorptr=point+32;directionptr=point+64;stack=base+32768;stop=stack+4096;allocator=stop+16
    u.mem_write(stop,b'\xdb\xe3');u.mem_write(0x4fda64,struct.pack('<I',allocator));u.mem_write(0x7fe938,struct.pack('<I',1));u.mem_write(0x7fe8b8,struct.pack('<I',template))
    def hook(uc,address,size,unused):
        if address!=allocator:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<2I',uc.mem_read(sp,8));assert n==428
        uc.reg_write(UC_X86_REG_EAX,base);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_light_init
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.POINTER(Runtime)]
    data=cmp.read_bytes();h=struct.unpack_from('<11I',data);offset=44+h[0]*264+h[1]*516;templates=[data[offset+i*103:offset+(i+1)*103] for i in range(h[2])]
    rng=random.Random(0x4cdd70)
    for case in range(4096):
        record=bytearray(templates[case%len(templates)])
        if case%2:
            for j in range(3):struct.pack_into('<f',record,80+j*4,rng.uniform(-8192,8192))
        xyz=(c.c_float*3)(*[rng.uniform(-10000,10000) for _ in range(3)]);color=(c.c_float*4)(*[rng.uniform(-100,300) for _ in range(4)])
        direction=(c.c_float*3)(*[rng.uniform(-2,2) for _ in range(3)]) if case%3 else None
        radius=c.c_float(rng.uniform(1,2000)).value;owner=rng.randrange(1,9)
        u.mem_write(base,b'\xa5'*428);u.mem_write(template,bytes(record));u.mem_write(point,bytes(xyz));u.mem_write(colorptr,bytes(color))
        if direction is not None:u.mem_write(directionptr,bytes(direction))
        u.mem_write(0x7febbc,struct.pack('<I',0x12345678));u.mem_write(stack,struct.pack('<6If',stop,owner,0,point,colorptr,directionptr if direction is not None else 0,radius));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(stop,stop+2,count=1);u.emu_start(0x4cdd70,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        out=Runtime();source=c.create_string_buffer(bytes(record));assert not fn(source,103,owner,xyz,color,direction,radius,c.byref(out))
        result=bytes(u.mem_read(base,428))
        fields=[(struct.pack('<I',out.light.owner),0),(struct.pack('<I',out.light.prepared.flags),4),(struct.pack('<f',out.phase),8),
                (bytes(out.light.position),12),(bytes(out.light.prepared.color),24),(bytes(out.base_position),0xf0),(bytes(out.base_color),0xfc),
                (bytes(out.light.direction),0x11c),(bytes(out.rotation),0x134),
                (struct.pack('<6f',out.light.prepared.extent,out.base_radius,out.light.prepared.radius,out.light.prepared.radius_squared,out.light.prepared.inverse_squared,out.factor),0x184),
                (struct.pack('<2I',out.remaining,out.total),0x19c)]
        for value,at in fields:assert value==result[at:at+len(value)],(case,hex(at),value.hex(),result[at:at+len(value)].hex())
        assert bytes(out.light.prepared.projected)==bytes(24) and bytes(out.light.prepared.planes)==bytes(32)
        assert struct.unpack('<I',u.mem_read(0x7febbc,4))[0]==base
        assert struct.unpack_from('<2I',result,0x1a4)==(template,0x12345678)
    return dict(result='PASS',cases=4096,templates=len(templates),scope='Full4cdd70 with real4cdd50/420c40/420220; only allocator hooked. All represented native state byte-exact; optional direction and arbitrary rotation parameters. Original pointer links checked separately, not native list insertion.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
