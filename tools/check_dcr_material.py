"""Compare native DCR material-cache reader with full original4688d0 cache path."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
class Part(c.Structure):
    _fields_=[(n,c.c_uint16) for n in ('x','y','width','height','texture','source_width','source_height')]
class Texture(c.Structure):
    _fields_=[('width',c.c_uint16),('height',c.c_uint16),('palette_offset',c.c_size_t),('pixel_offset',c.c_size_t)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x1000000);model=base;options=base+0x10000;name=base+0x20000;stack=base+0x30000;stop=stack+0x1000
    services={0x5d31c0:'alloc',0x5d31c4:'free',0x5d31cc:'exists',0x5d31d0:'open',0x5d31d4:'close',0x5d31d8:'read'}
    targets={}
    for i,(slot,service) in enumerate(services.items()):
        target=stop+16*(i+1);targets[target]=service;u.mem_write(slot,struct.pack('<I',target))
    u.mem_write(0x5d31b8,b'\0'*4)
    payload=b'';position=0;heap=0;requested=[]
    def word(at):return struct.unpack('<I',u.mem_read(at,4))[0]
    def string(at):return bytes(u.mem_read(at,512)).split(b'\0',1)[0].decode('ascii')
    def hook(uc,address,size,unused):
        nonlocal position,heap
        service=targets[address];sp=uc.reg_read(UC_X86_REG_ESP);value=0
        if service=='alloc':
            length=word(sp+4);value=heap;heap+=(length+15)&~15;assert heap<base+0x1000000
        elif service=='exists':requested.append(string(word(sp+4)));value=1
        elif service=='open':assert string(word(sp+4))==requested[-1];position=0;value=1
        elif service=='read':
            assert word(sp+4)==1
            length=word(sp+12);assert position+length<=len(payload)
            uc.mem_write(word(sp+8),payload[position:position+length]);position+=length;value=length
        uc.reg_write(UC_X86_REG_EAX,value);uc.reg_write(UC_X86_REG_EIP,word(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    for address in targets:u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    lib=c.CDLL(str(library.resolve()));lib.messiah_dcr_material_cache.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint,c.POINTER(Part),c.c_size_t,c.POINTER(Texture),c.c_size_t]
    files=sorted(p for p in root.rglob('*') if p.suffix.lower() in ('.000','.000max','.000med','.000min'));assert files
    total_parts=total_textures=total_pixels=0
    for path in files:
        payload=path.read_bytes();models=[p for p in path.parent.iterdir() if p.name.lower()==path.stem.lower()+'.dcr'];assert len(models)==1,path
        count=models[0].read_bytes()[0];texture_count=struct.unpack_from('<H',payload)[0]
        parts=(Part*count)();textures=(Texture*texture_count)();buf=c.create_string_buffer(payload)
        assert lib.messiah_dcr_material_cache(buf,len(payload),count,8,parts,len(parts),textures,len(textures))==texture_count,path
        u.mem_write(model,b'\0'*0x10000);u.mem_write(model,bytes([count]));u.mem_write(options,b'\0'*4096)
        quality={'.000':0,'.000max':1,'.000med':2,'.000min':3}[path.suffix.lower()]
        u.mem_write(options,struct.pack('<HH',0x200,8));u.mem_write(options+12,struct.pack('<H',quality))
        for i in range(count):u.mem_write(model+40+i*4,struct.pack('<I',model+0x1000+i*40))
        filename=(path.stem+'.dcr').encode();u.mem_write(name,filename+b'\0');u.mem_write(stack,struct.pack('<4I',stop,name,model,options));u.reg_write(UC_X86_REG_ESP,stack)
        heap=base+0x40000;requested.clear();u.emu_start(0x4688d0,stop,count=1000000)
        assert u.reg_read(UC_X86_REG_EIP)==stop and position==len(payload),path
        assert requested==[path.stem+path.suffix.lower()],(path,requested)
        assert bytes(parts)==bytes(u.mem_read(options+14,count*14)),path
        table=base+0x40000
        for i,part in enumerate(parts):assert word(model+0x1000+i*40+32)==table+part.texture*24,path
        for i,texture in enumerate(textures):
            desc=table+i*24;size=texture.width*texture.height
            assert bytes(u.mem_read(desc,4))==struct.pack('<HH',texture.width,texture.height),path
            palette=word(word(desc+8)+4);pixels=word(desc+12)
            assert bytes(u.mem_read(palette,768))==payload[texture.palette_offset:texture.palette_offset+768],path
            assert bytes(u.mem_read(pixels,size))==payload[texture.pixel_offset:texture.pixel_offset+size],path
            total_pixels+=size
        assert buf.raw[:len(payload)]==payload
        total_parts+=count;total_textures+=texture_count
    return dict(result='PASS',files=len(files),parts=total_parts,textures=total_textures,pixels=total_pixels,scope='Full original4688d0 cached8-bit path with only allocation/free and filesystem services replaced; palette callback disabled. Part mappings/rectangles, dimensions, palette bytes and pixel indices exact. No GPU upload, source-image fallback or16-bit corpus proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('root','exe','library'):p.add_argument(name,type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
