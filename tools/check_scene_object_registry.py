"""Compare original41cef0 registration and41ce30 removal, with no hooks."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Registry(c.Structure):
    _fields_=[('object',c.c_uint32*128),('scene',c.c_uint32*128)]
class Object(c.Structure):
    _fields_=[('token',c.c_uint32),('flags',c.c_uint32),('state',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,131072);model=base+4096;pool=base+8192;stack=base+100000;stop=base+120000
    lib=c.CDLL(str(library.resolve()));register=lib.messiah_scn_objects_register;remove=lib.messiah_scn_objects_remove
    register.argtypes=[c.POINTER(Registry),c.c_uint32,c.POINTER(Object),c.c_size_t,c.c_size_t,c.POINTER(c.c_size_t)]
    remove.argtypes=[c.POINTER(Registry),c.c_uint32]
    rng=random.Random(0x41cef0);insertions=0
    for case in range(512):
        n=case%151;objects=(Object*n)();blob=bytearray(n*256)
        registry=Registry()
        for i in range(128):
            occupied=case%4==0 or (case%4!=1 and rng.randrange(3)!=0)
            registry.object[i]=0x20000000+i*256 if occupied else 0
            registry.scene[i]=(base if i%3==0 else base+64) if occupied else 0
        old_count=sum(bool(x) for x in registry.object)
        u.mem_write(0x500484,bytes(registry.object));u.mem_write(0x500684,bytes(registry.scene))
        for i in range(n):
            flags=rng.choice([0,1,0x20,4,0x40,0x100,0x400,0x800,0x1000,0xffffffff])
            state=rng.randrange(256);objects[i]=Object(pool+i*256,flags,state)
            struct.pack_into('<I',blob,i*256+204,flags);blob[i*256+215]=state
            struct.pack_into('<I',blob,i*256+240,pool+(i+1)*256 if i+1<n else 0)
        if blob:u.mem_write(pool,bytes(blob))
        u.mem_write(base+28,struct.pack('<I',model));u.mem_write(model+60,struct.pack('<I',pool if n else 0))
        u.mem_write(stack,struct.pack('<II',stop,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41cef0,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        added=c.c_size_t(999)
        assert register(c.byref(registry),base,objects,n,n*129,c.byref(added))==0
        assert bytes(registry.object)==bytes(u.mem_read(0x500484,512)),case
        assert bytes(registry.scene)==bytes(u.mem_read(0x500684,512)),case
        assert added.value==sum(bool(x) for x in registry.object)-old_count
        insertions+=added.value
        for i in range(n):blob[i*256+215]=objects[i].state
        if blob:assert bytes(blob)==bytes(u.mem_read(pool,len(blob))),case
        u.mem_write(stack,struct.pack('<II',stop,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41ce30,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert remove(c.byref(registry),base)==0
        assert bytes(registry.object)==bytes(u.mem_read(0x500484,512)),case
        assert bytes(registry.scene)==bytes(u.mem_read(0x500684,512)),case
    return dict(cases=512,insertions=insertions,hooks=0,status='pass',scope='complete registration/free-slot search and scene removal; explicit runtime object order')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args()
    print(json.dumps(check(a.exe,a.library),sort_keys=True))
