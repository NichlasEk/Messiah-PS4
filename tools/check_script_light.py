"""Compare type30 vector/scalar resolution with original45ba40 prefix."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_actor_variables import Variables
class Decoded(c.Structure):
    _fields_=[('template_index',c.c_uint32),('selector',c.c_float),('position',c.c_float*3),('color',c.c_float*3),('direction',c.c_float*3),('radius',c.c_float)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EDI,UC_X86_REG_ESI,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,131072);actor=base+1024;local=base+4096;glob=base+8192;params=base+12288;frame=base+100000
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
    fn=c.CDLL(str(library.resolve())).messiah_script_light_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Variables),c.POINTER(Variables),c.c_void_p,c.c_size_t,c.POINTER(Decoded)]
    rng=random.Random(30);parameter_cases=0
    for case in range(4096):
        tables=[];buffers=[];views=[]
        for address in [local,glob]:
            table=bytearray(68)
            for i in range(3):
                table[i*8+2]=rng.choice([2,5]);struct.pack_into('<I',table,i*8+4,32+i*12)
                struct.pack_into('<3f',table,32+i*12,*[rng.uniform(-1000,1000) for _ in range(3)])
            table[26]=1;struct.pack_into('<f',table,28,rng.uniform(1,1000))
            relocated=bytearray(table)
            for i in range(3):struct.pack_into('<I',relocated,i*8+4,address+32+i*12)
            u.mem_write(address,bytes(relocated));buffers.append(c.create_string_buffer(bytes(table)));views.append(Variables(c.addressof(buffers[-1]),68,4,68))
        use_params=case%3!=0;parameter_cases+=use_params
        parameter=b''.join(struct.pack('<Hf',rng.choice([1,16,32,64,112]),float(rng.randrange(3))) for _ in range(3))+struct.pack('<Hf',rng.choice([1,16]),3)
        pb=c.create_string_buffer(parameter);u.mem_write(params,parameter);u.mem_write(0x5ce328,struct.pack('<I',params if use_params else 0))
        op=bytearray(32);op[0]=30;op[1]=rng.choice([0,16,32,64,112])|rng.choice([0,8,128]);struct.pack_into('<I',op,4,rng.randrange(32));struct.pack_into('<H',op,8,0);struct.pack_into('<H',op,10,1);struct.pack_into('<H',op,2,2)
        struct.pack_into('<f',op,12,rng.choice([-1,0,2]));struct.pack_into('<f',op,16,3 if op[1]&136 else rng.uniform(1,1000))
        u.mem_write(base,bytes(op));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.emu_start(0x45ba40,0x4605df,count=3000);assert u.reg_read(UC_X86_REG_EIP)==0x4605df
        source=c.create_string_buffer(bytes(op));out=Decoded();assert not fn(source,32,c.byref(views[0]),c.byref(views[1]),pb if use_params else None,4 if use_params else 0,c.byref(out))
        for reg,value in [(UC_X86_REG_EBX,out.position),(UC_X86_REG_EDI,out.color),(UC_X86_REG_ESI,out.direction)]:
            ptr=struct.unpack('<I',u.mem_read(u.reg_read(reg)+4,4))[0];assert bytes(value)==bytes(u.mem_read(ptr,12)),case
        radius=struct.unpack('<d',u.mem_read(frame-0xa8,8))[0];assert struct.pack('<f',out.radius)==struct.pack('<f',radius)
        assert out.template_index==struct.unpack_from('<I',op,4)[0] and out.selector==struct.unpack_from('<f',op,12)[0]
    return dict(result='PASS',cases=4096,parameter_cases=parameter_cases,scope='Original45ba40..4605df including real44db10/44d990 without hooks. Defined vector3 operands and float radius match; fourth color component is original out-of-allocation data and deliberately not read.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
