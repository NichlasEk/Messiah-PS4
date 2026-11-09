"""Verify 3DX startup point metadata against original481091..4810d1."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from formats import read_scene

def check(exe,folder,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;scene=base+4096;frame=base+8192;u.mem_map(base,16384)
    u.mem_write(scene+28,struct.pack('<I',base));u.mem_write(frame-24,struct.pack('<I',scene));u.reg_write(UC_X86_REG_EBP,frame)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_3dx_spawn_point;fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(c.c_float)]
    files=sorted((folder/'3dxprj').glob('*.3dx'));by_name={p.name.lower():p for p in files};present=0
    for p in files:
        header=p.read_bytes()[:128];u.mem_write(base,header);u.mem_write(0x71530c,b'\xa5'*12)
        u.emu_start(0x481091,0x4810d1,count=50);assert u.reg_read(UC_X86_REG_EIP)==0x4810d1
        point=(c.c_float*3)();c.memset(point,0xa5,12);buf=c.create_string_buffer(header);status=fn(buf,len(header),point)
        assert status in (0,1) and bytes(point)==bytes(u.mem_read(0x71530c,12)),p.name
        assert (status==1)==(struct.unpack_from('<f',header,112)[0]==-1)
        present+=status==0
    scenes=[]
    for path in sorted(folder.glob('*.scn')):
        data=path.read_bytes();layout=read_scene(data);candidates=[]
        for row in layout['entries']:
            offset=8+row['index']*36
            if data[offset+20] and data[offset+21]:
                header=by_name[row['name'].lower()].read_bytes()[:128]
                if struct.unpack_from('<f',header,112)[0]!=-1:candidates.append(row['name'])
        scenes.append(dict(scene=path.name,default_start_sets=candidates))
    return dict(result='PASS',headers=len(files),points=present,absent=len(files)-present,scenes=scenes,
        scope='Original point-copy/sentinel block and scene default flag inventory. Runtime override/save state and complete level load are not executed.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('folder',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.folder,a.library),indent=2))
