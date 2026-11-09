"""Compare type30 post-resolution placement and suppression with original code."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_registry import Entry,Registry

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,131072);actor=base;model=base+1024;boneptr=base+2048;template=base+4096;op=base+4352;vec=base+4608;colorptr=vec+32;dirptr=vec+64;desc=base+4864;frame=base+100000;stack=frame-8192
    captured=[]
    def hook(uc,address,size,unused):
        if address!=0x4cdd70:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,owner,index,position,color,direction=struct.unpack('<6I',uc.mem_read(sp,24));radius=bytes(uc.mem_read(sp+24,4))
        captured.append((owner,index,bytes(uc.mem_read(position,12)),bytes(uc.mem_read(color,16)),bytes(uc.mem_read(direction,12)),radius))
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_light_spawn
    fp=c.POINTER(c.c_float);fn.argtypes=[c.POINTER(Registry),c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint32,c.c_uint32,c.c_float,c.c_float,fp,fp,fp,c.c_size_t,fp,fp,c.c_float,c.c_size_t]
    rng=random.Random(0x4605df);created=skipped=0
    for case in range(4096):
        entries=(Entry*1)();registry=Registry(entries,0,1,(c.c_uint32*3)(1,2,3));record=bytearray(103);struct.pack_into('<If',record,4,0,1);record[0]=8;record[102]=rng.randrange(2)
        selector=rng.choice([-1,0,.5,1,7]);gate=rng.choice([-1,0,1]);radius=c.c_float(rng.uniform(1,1000)).value
        position=(c.c_float*3)(*[rng.uniform(-1000,1000) for _ in range(3)]);vector=(c.c_float*3)(*[rng.uniform(-1000,1000) for _ in range(3)])
        color=(c.c_float*4)(*[rng.uniform(0,255) for _ in range(4)]);direction=(c.c_float*3)(*[rng.uniform(-1,1) for _ in range(3)]);bones=(c.c_float*96)(*[rng.uniform(-1000,1000) for _ in range(96)]);has_bones=case%11!=0
        u.mem_write(actor+24,bytes(position));u.mem_write(actor+16,struct.pack('<I',model));u.mem_write(actor+0x234,struct.pack('<I',7));u.mem_write(model+0x5c,struct.pack('<I',boneptr if has_bones else 0));u.mem_write(boneptr,bytes(bones))
        u.mem_write(vec,bytes(vector));u.mem_write(colorptr,bytes(color));u.mem_write(dirptr,bytes(direction))
        for i,ptr in enumerate([vec,colorptr,dirptr]):u.mem_write(desc+i*8,struct.pack('<BBHI',0,0,2,ptr))
        u.mem_write(template,bytes(record));u.mem_write(0x7fe8b8,struct.pack('<I',template));u.mem_write(0x7fe938,struct.pack('<I',1));u.mem_write(0x5bce18,struct.pack('<f',gate))
        operation=bytearray(32);operation[0]=30;struct.pack_into('<f',operation,12,selector);u.mem_write(op,bytes(operation))
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',op));u.mem_write(frame-0xa8,struct.pack('<d',radius));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.reg_write(UC_X86_REG_EBX,desc);u.reg_write(UC_X86_REG_EDI,desc+8);u.reg_write(UC_X86_REG_ESI,desc+16);captured.clear()
        u.emu_start(0x4605df,0x45ea56,count=3000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        source=c.create_string_buffer(bytes(record));rc=fn(c.byref(registry),source,103,0,1,7,selector,gate,position,vector,bones if has_bones else None,8,color,direction,radius,10)
        assert rc==(0 if captured else 1),(case,rc,captured)
        if captured:
            assert len(captured)==1;owner,index,pos,col,dire,rad=captured[0];r=entries[0].runtime
            assert (r.light.owner,entries[0].template_index,bytes(r.light.position),bytes(r.base_color),bytes(r.light.direction),struct.pack('<f',r.base_radius))==(owner,index,pos,col,dire,rad)
            created+=1
        else:assert registry.count==0;skipped+=1
    return dict(result='PASS',cases=4096,created=created,skipped=skipped,scope='Original4605df..45ea56 with real template lookup; only constructor argument capture hooked. Resolved operands supplied, not full type30 descriptor/scalar decoding.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
