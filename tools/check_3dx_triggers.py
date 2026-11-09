"""Compare original41d1e0 trigger records/mesh links/resource spans on real 3DX files."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
from check_trigger_camera_nearest import Point
class Trigger(c.Structure):
    _fields_=[('record_offset',c.c_size_t),('mesh',c.c_size_t),('auxiliary_offset',c.c_size_t),('payload_offset',c.c_size_t),('payload_size',c.c_size_t),('next',c.c_size_t),('flags',c.c_uint16),('object_id',c.c_int16),('active',c.c_uint8)]
class Geometry(c.Structure):
    _fields_=[('kind',c.c_uint32),('position',c.c_float*3),('radius',c.c_float),('planes',(c.c_float*4)*5)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x2000000);objects=base+4096;blob=base+0x400000;stack=base+0x1f00000;stop=stack+4096
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,n):u.mem_write(a,struct.pack('<I',n&0xffffffff))
    cursor=0;reads=[]
    def hook(uc,address,size,unused):
        nonlocal cursor
        if address!=0x424b50:return
        sp=uc.reg_read(UC_X86_REG_ESP);assert read(sp+4)==123 and read(sp+8)==0
        length=read(sp+12);assert cursor+length<=len(data)
        reads.append((cursor,length));ptr=blob+cursor;uc.mem_write(ptr,data[cursor:cursor+length]);cursor+=length
        uc.reg_write(UC_X86_REG_EAX,ptr);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=NativeAssets(library).lib;fn=lib.messiah_3dx_trigger
    fn.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(Trigger)]
    geometry=lib.messiah_3dx_trigger_geometry;geometry.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(Geometry)]
    cameras=lib.messiah_3dx_camera_points;cameras.argtypes=[c.POINTER(View),c.POINTER(Point),c.c_size_t,c.POINTER(c.c_size_t),c.c_size_t]
    stats=dict(camera_points=0,camera_sets=0,files=0,triggers=0,active=0,mesh_links=0,auxiliary=0,payloads=0,spheres=0,planes=0,nonfinite_radii=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0];n=struct.unpack_from('<H',data,20)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        records=view.geometry_end+sum(struct.unpack_from('<2I',data,40));cursor=records;reads.clear()
        u.mem_write(base,data[:128]);put(base+60,objects if nm else 0)
        for j,m in enumerate(meshes):
            u.mem_write(objects+j*248,data[m.object_offset:m.object_offset+248]);put(objects+j*248+240,objects+(j+1)*248 if j+1<nm else 0)
        u.mem_write(stack,struct.pack('<IIII',stop,123,base,0));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41d1e0,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert u.reg_read(UC_X86_REG_EAX)==68*n
        actual_reads=[] if not n else [(records,68*n)]
        for i in range(n):
            out=Trigger();assert not fn(c.byref(view),i,n+nm,c.byref(out)),(path.name,i)
            offset=records+i*68;p=blob+offset;flags=struct.unpack_from('<H',data,offset+42)[0]
            assert out.record_offset==offset and out.flags==flags
            assert out.next==(i+1 if i+1<n else c.c_size_t(-1).value)
            assert read(p+64)==(p+68 if i+1<n else 0)
            if out.active:
                assert read(p+56)==(objects+out.mesh*248 if out.mesh!=c.c_size_t(-1).value else 0)
                if out.auxiliary_offset:
                    assert read(p+36)==blob+out.auxiliary_offset;actual_reads.append((out.auxiliary_offset,152));stats['auxiliary']+=1
                if out.payload_size:
                    assert read(p+60)==blob+out.payload_offset;actual_reads.append((out.payload_offset,out.payload_size));stats['payloads']+=1
                stats['active']+=1;stats['mesh_links']+=out.mesh!=c.c_size_t(-1).value
            shape=Geometry();assert not geometry(c.byref(view),i,n+nm,c.byref(shape)),(path.name,i)
            if flags&0x20:
                pointer=read(p+36)
                assert shape.kind==(2 if pointer else 0)
                if pointer:
                    assert bytes(shape.planes)==bytes(u.mem_read(pointer+0x3c,80))
                    stats['planes']+=1
            else:
                assert shape.kind==1
                assert bytes(shape.position)==bytes(u.mem_read(p+12,12))
                assert c.string_at(c.addressof(shape)+Geometry.radius.offset,4)==bytes(u.mem_read(p+36,4))
                if not __import__('math').isfinite(shape.radius):stats['nonfinite_radii']+=1
                stats['spheres']+=1
            stats['triggers']+=1
        assert actual_reads==reads,(path.name,actual_reads,reads)
        nc=struct.unpack_from('<H',data,26)[0]
        camera_start=cursor+struct.unpack_from('<H',data,24)[0]*64
        cursor=camera_start;reads.clear();put(base+0x64,0)
        u.mem_write(stack,struct.pack('<III',stop,123,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41d310,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert u.reg_read(UC_X86_REG_EAX)==nc*16
        points=(Point*nc)();point_count=c.c_size_t(77)
        assert not cameras(c.byref(view),points,nc,c.byref(point_count),n+nc),(path.name,'camera')
        assert point_count.value==nc
        assert reads==([(camera_start,nc*16)] if nc else [])
        assert read(base+0x64)==(blob+camera_start if nc else 0)
        for i in range(nc):
            address=blob+camera_start+i*16
            assert bytes(points[i].position)==bytes(u.mem_read(address,12))
            assert points[i].next==(i+1 if i+1<nc else c.c_size_t(-1).value)
            assert read(address+12)==(address+16 if i+1<nc else 0)
        stats['camera_points']+=nc;stats['camera_sets']+=nc>0
        assert source.raw[:len(data)]==data
        stats['files']+=1
    return dict(result='PASS',**stats,scope='Complete original41d1e0 with only bounded file-read hook; mesh references, linked order and auxiliary/payload read spans compared. Decoded geometry compared to original loaded records and auxiliary plane arrays. Original41d310 camera coordinates and linked order also compared. No trigger execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
