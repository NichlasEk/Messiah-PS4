"""Audit particle script override copying against original constructor.
Uses real CMP actor descriptors/variables; only allocator is substituted.
"""
import argparse,hashlib,json,struct,ctypes as c
from pathlib import Path
from cmp import read_cmp

def check(exe,cmp_path,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x400000)
    descriptor=base;source=base+0x10000;dest=base+0x100000;instance=base+0x200000;args=base+0x210000;stack=base+0x220000;allocator=base+0x230000;program=base+0x240000
    u.mem_write(0x4fda64,struct.pack('<I',allocator));u.mem_write(0x4fdb50,bytes(4))
    allocations=[]
    def hook(uc,address,size,unused):
        if address!=allocator:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,n=struct.unpack('<2I',uc.mem_read(sp,8));assert n<0x100000
        allocations.append(n);uc.mem_write(dest,bytes([0xa5])*max(1,n))
        uc.reg_write(UC_X86_REG_EAX,dest);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    data=cmp_path.read_bytes();programs=[]
    layout=read_cmp(data,event_visitor=lambda k,o,n,count:programs.append((o,n)) if k==1 else None)
    offset=next(s['offset'] for s in layout['sections'] if s['section']=='header_5_programs')
    table=44+layout['header'][0]*264;template=data[table+41*516:table+42*516]
    class Span(c.Structure):_fields_=[('offset',c.c_size_t),('length',c.c_size_t)]
    class Spec(c.Structure):_fields_=[('program_ordinal',c.c_size_t),('descriptors',Span),('vectors',Span),('variable_count',c.c_uint16),('vector_count',c.c_uint16),('actor_id',c.c_int16)]
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_particle_script_spec
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(Spec)]
    lib.messiah_particle_script_resource_create.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_particle_script_resource_release.argtypes=[c.c_void_p]
    lib.messiah_particle_script_state_create.argtypes=[c.c_void_p,c.POINTER(c.c_void_p)]
    lib.messiah_particle_script_state_destroy.argtypes=[c.c_void_p]
    lib.messiah_particle_script_table.argtypes=[c.c_void_p,c.POINTER(c.c_void_p),c.POINTER(c.c_size_t),c.POINTER(c.c_size_t)]
    lib.messiah_particle_script_vector.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_particle_script_cache_create.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_particle_script_cache_get.argtypes=[c.c_void_p,c.c_int32,c.POINTER(c.c_void_p)]
    lib.messiah_particle_script_cache_destroy.argtypes=[c.c_void_p]
    cmp_buffer=c.create_string_buffer(data)
    cache=c.c_void_p()
    assert not lib.messiah_particle_script_cache_create(cmp_buffer,len(data),layout['header'][5],1024*1024,c.byref(cache))
    cases=variables=vectors=0;zero=0
    for ordinal in range(layout['header'][5]):
        record=bytearray(data[offset:offset+28]);actor_id=struct.unpack_from('<h',record,6)[0];count=struct.unpack_from('<H',record,14)[0]
        start=offset+28;end=programs[ordinal][0];offset=sum(programs[ordinal])
        if actor_id==-1:continue # This value disables the particle override.
        assert count<32768
        local=bytearray(data[start:end]);cursor=count*8
        for i in range(count):
            if local[i*8+2] in (2,5):
                struct.pack_into('<I',local,i*8+4,source+cursor);cursor+=12;vectors+=1
        assert cursor==len(local)
        spec=Spec();assert not fn(cmp_buffer,len(data),actor_id,c.byref(spec))
        assert spec.program_ordinal==ordinal and spec.actor_id==actor_id
        assert spec.variable_count==count and spec.descriptors.offset==start and spec.descriptors.length==count*8
        assert spec.vectors.offset==start+count*8 and spec.vectors.length==len(local)-count*8
        assert spec.vector_count*12==spec.vectors.length
        struct.pack_into('<3I',record,16,source,program,0)
        u.mem_write(descriptor,bytes(record));u.mem_write(0x5d25a8,struct.pack('<I',descriptor))
        if local:u.mem_write(source,bytes(local))
        prepared=bytearray(template);prepared[0x184:0x188]=bytes(4)
        u.mem_write(0x5c1e30+41*516,bytes(prepared));u.mem_write(0x5c1e2c,bytes(4));u.mem_write(instance,bytes(516))
        u.mem_write(args+0x1c,struct.pack('<i',actor_id));u.mem_write(args+0x28,bytes(4));u.mem_write(stack+0xdc,struct.pack('<I',41*516))
        for reg,value in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBX,args),(UC_X86_REG_EBP,instance),(UC_X86_REG_ESI,0x5c1e30+41*516)]:u.reg_write(reg,value)
        allocations.clear();u.emu_start(0x43b0c5,0x43b210,count=100000)
        assert u.reg_read(UC_X86_REG_EIP)==0x43b210 and allocations==[count*8],ordinal
        out=bytes(u.mem_read(instance,516))
        assert struct.unpack_from('<h',out,0x152)[0]==actor_id
        assert struct.unpack_from('<H',out,0x17c)[0]==count
        assert struct.unpack_from('<2I',out,0x180)==(dest,program)
        assert bytes(u.mem_read(dest,count*8))==bytes(local[:count*8])
        assert bytes(u.mem_read(source,len(local)))==bytes(local)
        resource=c.c_void_p();states=[c.c_void_p(),c.c_void_p()]
        try:
            assert not lib.messiah_particle_script_cache_get(cache,actor_id,c.byref(resource))
            repeated=c.c_void_p()
            assert not lib.messiah_particle_script_cache_get(cache,actor_id,c.byref(repeated)) and repeated.value==resource.value
            for state in states:assert not lib.messiah_particle_script_state_create(resource,c.byref(state))
            pointers=[]
            for state in states:
                pointer=c.c_void_p();native_count=c.c_size_t();native_ordinal=c.c_size_t()
                assert not lib.messiah_particle_script_table(state,c.byref(pointer),c.byref(native_count),c.byref(native_ordinal))
                assert native_count.value==count and native_ordinal.value==ordinal
                native=bytearray(c.string_at(pointer,count*8));pointers.append(pointer.value)
                expected=bytearray(local[:count*8])
                for j in range(count):
                    if expected[j*8+2] in (2,5):
                        address=struct.unpack_from('<I',expected,j*8+4)[0]
                        struct.pack_into('<I',expected,j*8+4,address-source)
                assert native==expected
            if count:assert pointers[0]!=pointers[1]
            for j in range(count):
                if local[j*8+2] not in (2,5):continue
                a=c.c_void_p();b=c.c_void_p()
                assert not lib.messiah_particle_script_vector(states[0],j,c.byref(a))
                assert not lib.messiah_particle_script_vector(states[1],j,c.byref(b))
                original_address=struct.unpack_from('<I',local,j*8+4)[0]
                assert a.value==b.value and c.string_at(a,12)==bytes(u.mem_read(original_address,12))
        finally:
            for state in states:lib.messiah_particle_script_state_destroy(state)
        cases+=1;variables+=count;zero+=count==0
    lib.messiah_particle_script_cache_destroy(cache)
    return dict(result='PASS',cached_script_resources=cases,native_owned_states=cases*2,actors=cases,descriptors=variables,shared_vector_pointers=vectors,zero_variable_actors=zero,scope='Original43b0c5..43b210 with real440650 and actual CMP descriptors. Allocator substituted; program pointer explicit opaque identity. Only descriptor table copied; vector payloads remain shared with template source. No particle script execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('cmp',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.cmp,a.library),indent=2))
