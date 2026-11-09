"""Compare152-byte scene-record mesh binding against original41d160 without hooks."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
class Binding(c.Structure):
    _fields_=[('record_offset',c.c_size_t),('mesh',c.c_size_t),('next',c.c_size_t),('serialized_reference',c.c_uint32),('selector',c.c_uint16),('object_id',c.c_uint16),('lookup',c.c_uint8)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x2000000);objects=base+4096;records=base+0x400000;stack=base+0x1f00000;stop=stack+4096
    def put(a,n):u.mem_write(a,struct.pack('<I',n&0xffffffff))
    lib=NativeAssets(library).lib;fn=lib.messiah_3dx_binding
    fn.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(Binding)]
    stats=dict(files=0,records=0,lookups=0,matches=0,absent=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0];n=struct.unpack_from('<H',data,22)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        u.mem_write(base,data[:128]);put(base+60,objects if nm else 0);put(base+92,records if n else 0)
        for i,m in enumerate(meshes):
            u.mem_write(objects+i*248,data[m.object_offset:m.object_offset+248]);put(objects+i*248+240,objects+(i+1)*248 if i+1<nm else 0)
        for i in range(n):
            u.mem_write(records+i*152,data[128+i*152:128+(i+1)*152]);put(records+i*152+148,records+(i+1)*152 if i+1<n else 0)
        u.mem_write(stack,struct.pack('<II',stop,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41d160,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        for i in range(n):
            out=Binding();assert not fn(c.byref(view),i,nm+1,c.byref(out))
            original=struct.unpack('<I',u.mem_read(records+i*152+144,4))[0]
            expected=(objects+out.mesh*248 if out.mesh!=c.c_size_t(-1).value else 0) if out.lookup else out.serialized_reference
            assert original==expected,(path.name,i,original,expected)
            assert out.record_offset==128+i*152 and out.next==(i+1 if i+1<n else c.c_size_t(-1).value)
            stats['records']+=1;stats['lookups']+=out.lookup;stats['matches']+=out.lookup and bool(original);stats['absent']+=out.lookup and not original
        assert source.raw[:len(data)]==data;stats['files']+=1
    return dict(result='PASS',**stats,scope='Original41d160 without hooks, owned record indices vs original linked records. Other152-byte record semantics and execution remain undecoded.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
