"""Compare native particle entry filters against original43af10, no substitutions."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768
    stops={0x43af8e:0,0x43af7a:1,0x43bf5d:2,0x43b0ae:0,0x43bde5:2,0x43bdfa:3}
    def observe(uc,address,size,unused):
        if address in stops:uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,observe)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_particle_entry_gate
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint8,c.c_float,c.c_float]
    rng=random.Random(43);counts=[0,0,0]
    values=[float('-inf'),-2.0,-0.0,0.0,1.9999998807907104,2.0,2.000000238418579,float('inf'),float('nan')]
    for case in range(4096):
        data=bytearray(rng.randbytes(516));struct.pack_into('<h',data,0x15c,rng.choice([-32768,-1,0,1,2,3,32767]))
        data[0x18c]=rng.choice([0,1,255]);mode=rng.choice([0,0,1,255]);a=rng.choice(values);b=rng.choice(values)
        u.mem_write(0x5c1e30,bytes(data));u.mem_write(0x4f7124,struct.pack('<f',a));u.mem_write(0x5bce18,struct.pack('<f',b))
        u.mem_write(stack,struct.pack('<10I',base,0,0,0,0,0,0xffffffff,0,0,mode));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43af10,base,count=1000);pc=u.reg_read(UC_X86_REG_EIP);assert pc in stops
        expected=stops[pc];buf=c.create_string_buffer(bytes(data));before=buf.raw
        assert fn(buf,516,mode,a,b)==expected,case
        assert buf.raw==before and bytes(u.mem_read(0x5c1e30,516))==bytes(data)
        assert fn(buf,515,mode,a,b)==-1
        counts[expected]+=1
    gate=lib.messiah_particle_scene_gate;gate.argtypes=[c.c_uint8]*4
    scene_cases=0
    for present in [0,1]:
        for enabled in [0,1,255]:
            for loaded in [0,1,255]:
                for mode in [0,1,255]:
                    u.mem_write(base+22,bytes([enabled,loaded]));u.mem_write(base+4096+0x28,bytes([mode]))
                    u.reg_write(UC_X86_REG_EAX,base if present else 0);u.reg_write(UC_X86_REG_EBX,base+4096)
                    u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x43bdc7,base+8192,count=100)
                    pc=u.reg_read(UC_X86_REG_EIP);assert pc in (0x43b0ae,0x43bde5,0x43bdfa)
                    assert gate(present,enabled,loaded,mode)==stops[pc]
                    scene_cases+=1
    return dict(result='PASS',cases=4096,selected_scene_cases=scene_cases,continue_resource_lookup=counts[0],silent_reject=counts[1],counted_reject=counts[2],scope='Original43af10 before resource lookup or rejection epilogues; signed field15c, mode, suppression18c and float boundaries including NaN/infinities. Also original43bdc7 selected-scene gate; no scene lookup, actual visibility or full constructor integration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
