"""Compare owned native AI constructor records with original allocation/init code."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from cmp import read_cmp

class AI(c.Structure):
    _fields_=[('record',c.c_uint8*444),('group',c.c_uint8*64),('valid',c.c_uint32)]

def check(exe,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;record=base+8192;group=base+12288;stack=base+32768;allocator=base+60000
    u.mem_map(base,65536);u.mem_write(allocator,b'\xc3');u.mem_write(0x4fda64,struct.pack('<I',allocator))
    def alloc(uc,address,size,unused):
        esp=uc.reg_read(UC_X86_REG_ESP)
        assert struct.unpack('<I',uc.mem_read(esp+4,4))[0]==64
        uc.reg_write(UC_X86_REG_EAX,group)
    u.hook_add(UC_HOOK_CODE,alloc,begin=allocator,end=allocator)
    lib=c.CDLL(str(library.resolve()));lib.messiah_ai_init.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(AI)]
    data=cmp_path.read_bytes();layout=read_cmp(data)
    offset=next(s['offset'] for s in layout['sections'] if s['section']=='header_3_records')
    cases=[]
    for _ in range(layout['header'][3]):
        h=data[offset:offset+542];offset+=542+struct.unpack_from('<I',data,offset)[0]
        if h[8]&0x18:cases.append(h)
    real=len(cases);rng=random.Random(0x442b74)
    for _ in range(2048):
        h=bytearray(rng.randbytes(542));h[8]|=8;cases.append(bytes(h))
    for h in cases:
        serial=rng.getrandbits(32)
        u.mem_write(base,h);u.mem_write(actor,bytes(1024));u.mem_write(record,b'\xa5'*444);u.mem_write(group,b'\xa5'*64)
        u.mem_write(0x5d2570,struct.pack('<I',serial))
        u.reg_write(UC_X86_REG_EAX,record);u.reg_write(UC_X86_REG_EBX,actor);u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x442b74,0x442c55,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==0x442c55
        expected=bytearray(u.mem_read(record,444))
        assert struct.unpack_from('<I',expected,0x17a)[0]==group
        expected[0x17a:0x17e]=bytes(4)
        actual=AI();source=c.create_string_buffer(h)
        assert not lib.messiah_ai_init(source,len(h),serial,c.byref(actual))
        assert bytes(actual.record)==bytes(expected)
        assert bytes(actual.group)==bytes(u.mem_read(group,64)) and actual.valid==1
        assert struct.unpack('<I',u.mem_read(0x5d2570,4))[0]==(serial+1)&0xffffffff
    return dict(result='PASS',cases=len(cases),real_headers=real,scope='Original442b74..442c55 including real4b82f0, only group allocation hooked; pointer normalized to owned inline group. No AI tick/targets/world registry.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.cmp,a.library),indent=2))
