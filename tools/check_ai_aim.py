"""Compare complete44cc60 AI aim helper, including original math calls, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Candidate(c.Structure):
    _fields_=[('position',c.c_float*3),('type',c.c_uint8)]
class Aim(c.Structure):
    _fields_=[('position',c.c_float*3),('angle',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;stack=base+32768;stop=base+60000;actor=base;ai=base+1024;u.mem_map(base,65536)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_ai_aim
    fn.argtypes=[c.c_uint8,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(Candidate),c.c_float,c.POINTER(c.POINTER(Candidate)),c.c_size_t,c.c_int32,c.c_size_t,c.POINTER(Aim)]
    query=lib.messiah_ai_aim_query;query.argtypes=[c.POINTER(Aim),c.POINTER(c.c_int32)]
    rng=random.Random(9);target_cases=0;contact_cases=0
    for case in range(8192):
        has_ai=case%7!=0;has_target=has_ai and case%5==0;count=rng.randrange(21);mask=rng.randrange(-2147483648,2147483648)
        pos=(c.c_float*3)(*[rng.uniform(-10000,10000) for _ in range(3)])
        matrix=(c.c_float*12)(*[rng.uniform(-1,1) for _ in range(12)]);matrix[5]=rng.choice([0,0.01,-0.01,0.1,1])
        state=Aim((c.c_float*3)(1,2,3),7);target_angle=c.c_float(rng.uniform(-4096,4096))
        data=bytearray(768);struct.pack_into('<3f',data,0x18,*pos);struct.pack_into('<12f',data,0x78,*matrix)
        data[0x248:0x258]=bytes(state);struct.pack_into('<I',data,0x258,ai if has_ai else 0);u.mem_write(actor,bytes(data))
        record=bytearray(444);struct.pack_into('<i',record,0xb8,count);struct.pack_into('<f',record,0x38,target_angle.value)
        candidates=[];pointers=(c.POINTER(Candidate)*count)();target=None
        for i in range(count+1):
            item=Candidate((c.c_float*3)(*[rng.uniform(-10000,10000) for _ in range(3)]),rng.randrange(256));candidates.append(item)
            ptr=base+2048+i*768;blob=bytearray(768);struct.pack_into('<3f',blob,0x18,*item.position);blob[0x18d]=item.type;u.mem_write(ptr,bytes(blob))
            if i==count:
                if has_target:target=c.pointer(item);struct.pack_into('<I',record,0x1c,ptr)
            elif i%4:
                pointers[i]=c.pointer(item);struct.pack_into('<I',record,0xbc+8*i,ptr)
        u.mem_write(ai,bytes(record));u.mem_write(stack,struct.pack('<IIif',stop,actor,mask,rng.uniform(-1000,1000)));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x44cc60,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(has_ai,pos,matrix,target,target_angle,pointers,count,mask,count,c.byref(state))
        expected=bytes(u.mem_read(actor+0x248,16));assert bytes(state)==expected,(case,struct.unpack('<4f',bytes(state)),struct.unpack('<4f',expected))
        target_cases+=has_target;contact_cases+=has_ai and not has_target
    for case in range(8192):
        # Finite raw float bits cover subnormals, huge exponents and signed values.
        bits=rng.getrandbits(32)
        if bits&0x7f800000==0x7f800000:bits^=0x00800000
        state=Aim();state.angle=struct.unpack('<f',struct.pack('<I',bits))[0]
        u.mem_write(actor+0x254,struct.pack('<I',bits));u.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,95,rng.randrange(-2147483648,2147483648),base+4096));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x44e1f0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        result=c.c_int32();assert not query(c.byref(state),c.byref(result))
        assert result.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value,(case,bits)
    return dict(query95_cases=8192,result='PASS' ,cases=8192,target_cases=target_cases,contact_cases=contact_cases,scope='Full44cc60 including420090 normalization and44df80 angle, no hooks. No-AI, target bypass, null contacts, ordered last-match and conditional facing normalization; finite geometry.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
