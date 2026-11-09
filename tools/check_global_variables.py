"""Verify owned global vector relocation against original global loader loop."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from check_actor_variables import Variables
from cmp import read_cmp
class Info(c.Structure):
    _fields_=[('owner_offset',c.c_size_t),('variable_offset',c.c_size_t),('variable_count',c.c_uint32),('owner_kind',c.c_uint32),('owner_index',c.c_uint32)]

def check(exe,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_EDX,UC_X86_REG_EAX,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;stack=base+0xf0000;u.mem_map(base,0x100000)
    data=cmp_path.read_bytes();programs=[];read_cmp(data,event_visitor=lambda k,o,n,count:programs.append((o,n)) if k==1 else None)
    ordinal=len(programs)-1;source=c.create_string_buffer(data);lib=c.CDLL(str(library.resolve()))
    lib.messiah_cmp_program_info.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Info)]
    fn=lib.messiah_global_variables_from_cmp;fn.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Variables)]
    info=Info();assert not lib.messiah_cmp_program_info(source,len(data),ordinal,c.byref(info)) and info.owner_kind==0
    state=Variables();assert fn(source,len(data),ordinal,c.byref(state))==-2
    output=c.create_string_buffer(state.size);state.data=c.addressof(output);state.capacity=state.size
    assert not fn(source,len(data),ordinal,c.byref(state))
    size=programs[-1][0]-info.variable_offset
    assert size==state.size and state.count==info.variable_count
    original=data[info.variable_offset:info.variable_offset+size];u.mem_write(base,original)
    cursor=state.count*8;reads=0
    def supply(uc,address,length,unused):
        nonlocal cursor,reads
        sp=uc.reg_read(UC_X86_REG_ESP)
        assert struct.unpack('<I',uc.mem_read(sp+12,4))[0]==12 and cursor+12<=size
        ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_EAX,base+cursor);cursor+=12;reads+=1
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,supply,begin=0x424b50,end=0x424b50)
    u.mem_write(0x5d25c4,struct.pack('<I',state.count));u.mem_write(stack+16,struct.pack('<I',123))
    for reg,val in [(UC_X86_REG_EBX,base),(UC_X86_REG_EBP,0),(UC_X86_REG_EDX,state.count),(UC_X86_REG_ESP,stack)]:u.reg_write(reg,val)
    u.emu_start(0x4b41f0,0x4b416c,count=100000)
    assert u.reg_read(UC_X86_REG_EIP)==0x4b416c and cursor==size
    expected=bytearray(u.mem_read(base,size))
    for i in range(state.count):
        if expected[i*8+2] in (2,5):
            ptr=struct.unpack_from('<I',expected,i*8+4)[0];struct.pack_into('<I',expected,i*8+4,ptr-base)
    assert bytes(output)[:size]==expected
    # Scalar and vector copies must be independent of both original input and a second instance.
    other=c.create_string_buffer(size);copy=Variables(c.addressof(other),size,0,0)
    assert not fn(source,len(data),ordinal,c.byref(copy));output[0]=b'\xa5'
    assert bytes(other)[:size]==expected and source.raw[:len(data)]==data
    return dict(result='PASS',variables=state.count,vectors=reads,bytes=size,scope='Original4b41f0 relocation loop with bounded stream provider; normalized pointers, independent owned copies. No vector script execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.cmp,a.library),indent=2))
