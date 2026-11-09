"""Compare native optional grid spans with original41d650 and all local cells."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
class Grid(c.Structure):
    _fields_=[('header_offset',c.c_size_t),('cells_offset',c.c_size_t),('count',c.c_size_t),('origin',c.c_float*3),('parameter',c.c_uint32),('dimensions',c.c_uint32*3)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x2000000);blob=base+0x100000;stack=base+0x1f00000;stop=stack+4096
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    cursor=0;reads=[]
    def hook(uc,address,size,unused):
        nonlocal cursor
        if address!=0x424b50:return
        sp=uc.reg_read(UC_X86_REG_ESP);assert read(sp+4)==123 and read(sp+8)==0
        length=read(sp+12);assert cursor+length<=len(data)
        ptr=blob+cursor
        if length:uc.mem_write(ptr,data[cursor:cursor+length])
        reads.append((cursor,length));cursor+=length
        uc.reg_write(UC_X86_REG_EAX,ptr);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook);lib=NativeAssets(library).lib
    lib.messiah_3dx_grid.argtypes=[c.POINTER(View),c.c_size_t,c.POINTER(Grid)]
    lib.messiah_3dx_grid_cell.argtypes=[c.POINTER(View),c.POINTER(Grid),c.c_size_t,c.POINTER(c.c_uint32)]
    stats=dict(files=0,grids=0,cells=0,absent=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        grid=Grid();c.memset(c.byref(grid),0xa5,c.sizeof(grid));before=bytes(grid)
        status=lib.messiah_3dx_grid(c.byref(view),1000000,c.byref(grid))
        present=bool(struct.unpack_from('<I',data,84)[0]);assert status==(0 if present else 1)
        if not present:assert bytes(grid)==before
        # Independent structural walk locates original file cursor.
        cursor=128+152*struct.unpack_from('<H',data,22)[0];ng=struct.unpack_from('<H',data,36)[0];groups=cursor;cursor+=16*ng
        for g in range(ng):
            n=struct.unpack_from('<H',data,groups+16*g)[0];flags=struct.unpack_from('<H',data,groups+16*g+8)[0];nodes=cursor;cursor+=28*n
            for j in range(n):cursor+=4*data[nodes+28*j+18]+(280 if flags&1 else 0)
        start=cursor;reads.clear();u.mem_write(base,data[:128]);u.mem_write(stack,struct.pack('<III',stop,123,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41d650,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        if present:
            assert grid.header_offset==start and grid.cells_offset==start+32
            assert reads==[(start,32),(start+32,grid.count*4)]
            assert u.reg_read(UC_X86_REG_EAX)==32+4*grid.count
            assert read(base+84)==blob+start and read(blob+start+28)==blob+grid.cells_offset
            assert bytes(grid.origin)==data[start:start+12] and grid.parameter==struct.unpack_from('<I',data,start+12)[0]
            assert list(grid.dimensions)==list(struct.unpack_from('<3I',data,start+16))
            value=c.c_uint32()
            for i in range(grid.count):
                assert not lib.messiah_3dx_grid_cell(c.byref(view),c.byref(grid),i,c.byref(value))
                assert value.value==struct.unpack_from('<I',data,grid.cells_offset+4*i)[0]
            stats['grids']+=1;stats['cells']+=grid.count
        else:assert not reads and u.reg_read(UC_X86_REG_EAX)==0;stats['absent']+=1
        stats['files']+=1
    return dict(result='PASS',**stats,scope='Complete41d650 with file-read hook only; independent layout walk, header, pointer relocation and all flat cells. Grid meaning/spatial lookup not implemented.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
