"""Check native SCN records and original pre-load scene initialization slice."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
class View(c.Structure):
    _fields_=[('data',c.c_void_p),('size',c.c_size_t),('count',c.c_uint16)]
class Entry(c.Structure):
    _fields_=[('id',c.c_uint16),('owner_flags',c.c_uint16),('filename',c.c_char*16),('initial_spawn',c.c_uint8),('initial_load',c.c_uint8),('enabled',c.c_uint8),('serialized_loaded',c.c_uint8),('opaque',c.c_uint8*4),('serialized_model',c.c_uint32),('serialized_next',c.c_uint32)]
class Initial(c.Structure):
    _fields_=[('entry',Entry),('next',c.c_size_t),('loaded',c.c_uint8)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);model=base+4096;frame=base+8192
    put=lambda a,n:u.mem_write(a,struct.pack('<I',n&0xffffffff))
    lib=c.CDLL(str(library.resolve()));lib.messiah_scn_open.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(View)]
    lib.messiah_scn_entry.argtypes=[c.POINTER(View),c.c_size_t,c.POINTER(Entry)]
    lib.messiah_scn_initial.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(Initial)]
    files=records=cases=0;index={p.name.lower():p for p in (root/'3dxprj').iterdir()}
    for path in sorted(root.glob('*.scn')):
        data=path.read_bytes();source=c.create_string_buffer(data);view=View();assert not lib.messiah_scn_open(source,len(data),c.byref(view))
        for i in range(view.count):
            disk=data[8+36*i:8+36*(i+1)];entry=Entry();assert not lib.messiah_scn_entry(c.byref(view),i,c.byref(entry))
            assert bytes(entry)==disk
            assert entry.filename.decode().lower() in index
            for selected in (c.c_size_t(-1).value,i,(i+1)%view.count):
                out=Initial();assert not lib.messiah_scn_initial(c.byref(view),i,selected,c.byref(out))
                u.mem_write(base,disk);put(base+28,model);put(frame-24,base);put(frame-32,i)
                put(0x4f74d8,selected);u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-1024)
                u.reg_write(UC_X86_REG_EBX,model);u.reg_write(UC_X86_REG_ESI,1234)
                u.emu_start(0x48101d,0x481058,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x481058
                original=bytes(u.mem_read(base,36))
                assert out.entry.initial_spawn==original[20] and out.entry.initial_load==original[21]
                assert out.entry.enabled==original[22] and out.loaded==original[23]==0
                assert bytes(out.entry.opaque)==original[24:28]
                assert out.next==(i+1 if i+1<view.count else c.c_size_t(-1).value)
                cases+=1
            records+=1
        assert source.raw[:len(data)]==data
        files+=1
    # Malformed names, truncations, and markers never replace a previous view.
    before=bytes(view)
    for malformed in (b'',b'\1\0\x7f\0'+bytes(4),struct.pack('<HHI',1,127,0)+bytes(4)+b'x'*16+bytes(16)):
        source=c.create_string_buffer(malformed)
        assert lib.messiah_scn_open(source,len(malformed),c.byref(view))==-1 and bytes(view)==before
    return dict(result='PASS',files=files,records=records,initialization_cases=cases,scope='All SCN disk fields byte exact; all model filenames resolve. Original48101d..481058 without hooks verifies pre-load flag/byte25 initialization only, not loading/spawn activation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
