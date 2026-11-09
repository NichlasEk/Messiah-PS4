"""Verify native pending actor creation against complete original440cf0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Entry(c.Structure):
    _fields_=[('position',c.c_float*3),('matrix',c.c_float*12),('kind',c.c_uint32),('actor_id',c.c_int32),('scene',c.c_uint32),('script',c.c_int32),('serial',c.c_uint16),('has_script',c.c_uint8)]
class Pending(c.Structure):
    _fields_=[('entries',c.POINTER(Entry)),('count',c.c_size_t),('capacity',c.c_size_t),('next_serial',c.c_uint32)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);pos=base+2048;ang=pos+32;mat=pos+64;stack=base+32768;stop=stack+4096;allocator=stop+16
    u.mem_write(stop,b'\xdb\xe3');u.mem_write(0x4fda64,struct.pack('<I',allocator));allocated=base
    def hook(uc,address,size,unused):
        if address!=allocator:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<2I',uc.mem_read(sp,8));assert n==95
        uc.reg_write(UC_X86_REG_EAX,allocated);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_actor_pending_create
    fp=c.POINTER(c.c_float);fn.argtypes=[c.POINTER(Pending),c.c_uint32,c.c_int32,fp,fp,fp,c.c_uint32,c.c_uint8,c.c_int32]
    rng=random.Random(440);cases=0
    for world in range(1024):
        serial=rng.choice([0,65535,0xffffffff,rng.getrandbits(32)])
        entries=(Entry*4)();pending=Pending(entries,0,4,serial)
        u.mem_write(0x4f7120,struct.pack('<I',serial));u.mem_write(0x5d25b8,bytes(4))
        for step in range(4):
            allocated=base+step*128
            position=(c.c_float*3)(*[rng.uniform(-10000,10000) for _ in range(3)]) if cases%3 else None
            angles=(c.c_float*3)(*[rng.uniform(-8192,8192) for _ in range(3)]) if cases%4 in (1,2) else None
            matrix=(c.c_float*12)(*[rng.uniform(-10,10) for _ in range(12)]) if cases%4 in (2,3) else None
            for ptr,value in [(pos,position),(ang,angles),(mat,matrix)]:
                if value is not None:u.mem_write(ptr,bytes(value))
            kind=rng.getrandbits(32);actor=rng.randint(-32768,32767);scene=rng.getrandbits(32);flag=rng.randrange(256);script=rng.randint(-2147483648,2147483647)
            u.mem_write(stack,struct.pack('<9I',stop,kind,actor&0xffffffff,pos if position is not None else 0,ang if angles is not None else 0,mat if matrix is not None else 0,scene,flag,script&0xffffffff))
            u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(stop,stop+2,count=1);u.emu_start(0x440cf0,stop,count=10000)
            assert u.reg_read(UC_X86_REG_EIP)==stop and u.reg_read(UC_X86_REG_EAX)==allocated
            assert not fn(c.byref(pending),kind,actor,position,angles,matrix,scene,flag,script)
            assert pending.count==step+1 and pending.next_serial==struct.unpack('<I',u.mem_read(0x4f7120,4))[0]
            address=struct.unpack('<I',u.mem_read(0x5d25b8,4))[0]
            for i in range(pending.count):
                original=bytes(u.mem_read(address,95));native=entries[i]
                fields=[(bytes(native.position),0),(bytes(native.matrix),12),(struct.pack('<H',native.serial),60),(struct.pack('<i',native.actor_id),62),(struct.pack('<I',native.scene),70),(struct.pack('<I',native.kind),78),(bytes([native.has_script]),82),(struct.pack('<i',native.script),83)]
                for value,offset in fields:assert value==original[offset:offset+len(value)],(cases,i,offset,value.hex(),original[offset:offset+len(value)].hex())
                assert original[66:70]==bytes(4) and original[74:78]==bytes(4) and original[87:91]==bytes(4)
                address=struct.unpack_from('<I',original,91)[0]
            assert not address;cases+=1
    return dict(result='PASS',worlds=1024,creations=cases,scope='Full440cf0 with real420c40/420220; only allocation hooked. All represented fields, serial wrap and prepend order match. No actor instantiation, scene activation or script execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
