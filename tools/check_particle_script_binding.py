"""Compare mutable template script binding with original43b0c5..43b136."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBX,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);args=base+4096;stack=base+32768;descriptor=base+8192
    class Binding(c.Structure):_fields_=[('variables',c.c_uint32),('program',c.c_uint32),('count',c.c_uint16)]
    fn=c.CDLL(str(library.resolve())).messiah_particle_template_script
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(Binding)]
    rng=random.Random(430);lookups=[]
    def observe(uc,address,size,unused):
        if address==0x440650:lookups.append(address)
    u.hook_add(UC_HOOK_CODE,observe)
    counts=dict(cached=0,resolved=0,disabled=0)
    data=bytearray(rng.randbytes(516))
    for case in range(4096):
        # Preserve every fourth output for real sequential changes, otherwise vary all fields.
        if case%4==0:data=bytearray(rng.randbytes(516))
        override=rng.choice([-32768,-2,-1,0,7,32767]);old=rng.choice([override,7,-1])
        if case%4==0:
            struct.pack_into('<h',data,0x152,old);struct.pack_into('<I',data,0x184,rng.choice([0,rng.getrandbits(32)]))
        old=struct.unpack_from('<h',data,0x152)[0]
        expected_lookup=override!=-1 and (old!=override or not struct.unpack_from('<I',data,0x184)[0])
        binding=Binding(rng.getrandbits(32),rng.choice([0,rng.getrandbits(32)]),rng.randrange(32768))
        source=bytearray(28);struct.pack_into('<h',source,6,override);struct.pack_into('<H',source,14,binding.count)
        struct.pack_into('<2I',source,16,binding.variables,binding.program)
        u.mem_write(descriptor,bytes(source));u.mem_write(0x5d25a8,struct.pack('<I',descriptor))
        u.mem_write(0x5c1e30,bytes(data));u.mem_write(args+0x1c,struct.pack('<i',override));u.mem_write(stack+0xdc,bytes(4))
        u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBX,args);u.reg_write(UC_X86_REG_EBP,base)
        lookups.clear();u.emu_start(0x43b0c5,0x43b136,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==0x43b136 and len(lookups)==int(expected_lookup)
        native=c.create_string_buffer(bytes(data));before=native.raw
        status=fn(native,516,override,None)
        if expected_lookup:
            assert status==-2 and native.raw==before
            assert not fn(native,516,override,c.byref(binding))
        else:assert status==0
        assert native.raw[:516]==bytes(u.mem_read(0x5c1e30,516)),case
        data=bytearray(native.raw[:516]);counts['disabled' if override==-1 else 'resolved' if expected_lookup else 'cached']+=1
    return dict(result='PASS',cases=4096,**counts,scope='Original template mutation plus real440650; full516-byte match including sequential requests, warm cache and null program. No variable allocation or actual native constructor orchestration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
