"""Audit native image metadata against original cold-template resource binding.
Original image cache is supplied explicitly; no file-loader or GPU execution.
"""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path

def check(cmp_path,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x400000);stack=base+0x300000
    data=cmp_path.read_bytes();h=struct.unpack_from('<11I',data);table=44+h[0]*264
    at=table+h[1]*516+h[2]*103;headers={}
    for i in range(h[3]):
        n=542+struct.unpack_from('<I',data,at)[0];header=bytearray(data[at:at+542]);address=base+i*1024
        cached=base+0x100000+i*16
        struct.pack_into('<I',header,0x11c,cached)
        struct.pack_into('<I',header,0x21a,address+1024 if i+1<h[3] else 0)
        u.mem_write(address,bytes(header));headers[address]=(at,n,cached);at+=n
    u.mem_write(0x5d25ac,struct.pack('<I',base if h[3] else 0))
    def observe(uc,address,size,unused):
        if address in (0x43b068,0x43be9d,0x43bb12):uc.emu_stop()
    u.hook_add(UC_HOOK_CODE,observe)
    class Span(c.Structure):_fields_=[('offset',c.c_size_t),('length',c.c_size_t)]
    class Spec(c.Structure):_fields_=[('template_record',Span),('header',Span),('image_path',Span),('header_id',c.c_uint16),('header_flags',c.c_uint16),('radius',c.c_uint16)]
    fn=c.CDLL(str(library.resolve())).messiah_particle_image_spec
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Spec)]
    buf=c.create_string_buffer(data);counts=dict(resolved=0,rejected=0,other_resource=0,missing=0)
    for i in range(h[1]):
        record=bytearray(data[table+i*516:table+(i+1)*516]);out=Spec();c.memset(c.byref(out),0xa5,c.sizeof(out));before=bytes(out)
        result=fn(buf,len(data),i,c.byref(out))
        if result:assert bytes(out)==before
        if result==-2:counts['other_resource']+=1;continue
        record[0x1f4:0x200]=bytes(12) # Explicit cold template; cached headers remain supplied.
        u.mem_write(0x5c1e30+i*516,bytes(record));u.mem_write(stack+0xdc,struct.pack('<I',i*516))
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x43af8e,0x43b068,count=10000)
        pc=u.reg_read(UC_X86_REG_EIP)
        if result in (1,-1):
            assert pc in (0x43be9d,0x43bb12),(i,result,hex(pc))
            counts['rejected' if result==1 else 'missing']+=1;continue
        assert result==0 and pc==0x43b068,(i,result,hex(pc))
        bound=bytes(u.mem_read(0x5c1e30+i*516,516));header_ptr,cached=struct.unpack_from('<2I',bound,0x1f4)
        offset,length,expected_cache=headers[header_ptr]
        assert out.header.offset==offset and out.header.length==length and cached==expected_cache
        assert out.header_flags&255==bound[0xd4] and out.radius==struct.unpack_from('<H',bound,0x104)[0]
        path=data[offset+542:offset+length].split(b'\0')[0]
        assert data[out.image_path.offset:out.image_path.offset+out.image_path.length]==path
        counts['resolved']+=1
    return dict(result='PASS',templates=h[1],**counts,scope='Original43af8e to43b068 resource binding with real header lookup, explicit cold template and cached image handles; no file loading, atlas, visibility or VM integration.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
