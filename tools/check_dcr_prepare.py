"""Compare DCR initial scaling with original4677c0 on local actor resources."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
class View(c.Structure):
    _fields_=[('data',c.c_void_p),('size',c.c_size_t),('node_offset',c.c_size_t),('node_count',c.c_uint16)]
class Node(c.Structure):
    _fields_=[('record',c.c_uint8*140)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    files=sorted(p for p in root.rglob('*') if p.suffix.lower()=='.dcr');assert files
    base=0x10000000;extent=(max(p.stat().st_size for p in files)+4095)&~4095
    u.mem_map(base,extent+65536);options=base+extent;stack=options+32768;stop=stack+4096
    lib=c.CDLL(str(library.resolve()));lib.messiah_dcr_open.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(View)];lib.messiah_dcr_prepare.argtypes=[c.POINTER(View),c.c_float,c.POINTER(Node),c.c_size_t,c.POINTER(c.c_float)]
    cases=nodes=0
    for p in files:
        data=p.read_bytes();buffer=c.create_string_buffer(data);view=View();assert not lib.messiah_dcr_open(buffer,len(data),c.byref(view)),p
        nodes+=view.node_count
        for scale in (0,0.01,0.5,1,2,-1):
            scale=c.c_float(scale).value;u.mem_write(base,data);u.mem_write(options+0xee,struct.pack('<f',scale));u.mem_write(stack,struct.pack('<3I',stop,base,options));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x4677c0,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
            output=(Node*view.node_count)();value=c.c_float();assert not lib.messiah_dcr_prepare(c.byref(view),scale,output,len(output),c.byref(value)),(p,scale)
            assert struct.pack('<f',value.value)==bytes(u.mem_read(base+8,4)),(p,scale,'header')
            assert bytes(output)==bytes(u.mem_read(base+view.node_offset,view.node_count*140)),(p,scale,'nodes')
            assert struct.unpack('<I',u.mem_read(base+32,4))[0]==base+view.node_offset
            assert buffer.raw[:len(data)]==data
            cases+=1
    return dict(result='PASS',files=len(files),nodes=nodes,cases=cases,scope='Complete original4677c0 without hooks. Header scaling and all140B node records match for six scales; original relocation checked separately. Native file bytes remain immutable. Later DCR geometry/material stages and pose evaluation not implemented.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
