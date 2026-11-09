"""Compare mutable template image binding with original resource-cache branches."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);old_header=base;new_header=base+4096;stack=base+32768
    class Binding(c.Structure):_fields_=[('header',c.c_uint32),('image',c.c_uint32),('flags',c.c_uint16),('radius',c.c_uint16)]
    fn=c.CDLL(str(library.resolve())).messiah_particle_template_image
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(Binding)]
    lookups=[]
    def observe(uc,address,size,unused):
        if address==0x440610:lookups.append(address)
        if address in (0x43be9d,0x43bb12):uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,observe)
    rng=random.Random(438);counts=dict(warm=0,resolved=0,rejected=0)
    for case in range(4096):
        data=bytearray(rng.randbytes(516));data[0xce]=rng.randrange(2);data[0xd2]=rng.choice([1,255])
        header=rng.choice([0,old_header]);cached=rng.choice([0,base+8192]);image=rng.choice([0,base+12288]) if header else 0
        struct.pack_into('<H',data,0xd0,26);struct.pack_into('<2I',data,0x1f4,header,image)
        flags=rng.choice([0x42,0x10,0x20,0x30,0x101]);radius=rng.randrange(65536);missing=rng.randrange(8)==0
        binding=Binding(0 if missing else new_header,base+16384,flags,radius)
        old=bytearray(542);struct.pack_into('<I',old,0x11c,cached);u.mem_write(old_header,bytes(old))
        new=bytearray(542);struct.pack_into('<H',new,4,26);struct.pack_into('<H',new,6,flags)
        struct.pack_into('<H',new,0x20,radius);struct.pack_into('<I',new,0x11c,binding.image);u.mem_write(new_header,bytes(new))
        u.mem_write(0x5d25ac,struct.pack('<I',binding.header));u.mem_write(0x5c1e30,bytes(data))
        u.mem_write(stack+0xdc,bytes(4));u.reg_write(UC_X86_REG_ESP,stack)
        lookups.clear();u.emu_start(0x43af8e,0x43b068,count=1000)
        pc=u.reg_read(UC_X86_REG_EIP);assert pc in (0x43b068,0x43be9d,0x43bb12)
        native=c.create_string_buffer(bytes(data));before=native.raw
        status=fn(native,516,cached,None)
        if lookups:
            assert status==-3 and native.raw==before
            status=fn(native,516,cached,c.byref(binding))
        assert status==(0 if pc==0x43b068 else 1)
        assert native.raw[:516]==bytes(u.mem_read(0x5c1e30,516)),case
        counts['rejected' if status else 'resolved' if lookups else 'warm']+=1
    return dict(result='PASS',cases=4096,**counts,scope='Original43af8e..43b068 with real440610, explicit cached images; warm headers, cold lookups, missing headers and flag rejection. Whole516-byte mutations exact; no file loader/atlas or native constructor orchestration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
