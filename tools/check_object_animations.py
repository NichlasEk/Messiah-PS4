"""Compare native object animation spans/initialization with original41db90."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
class Animation(c.Structure):
    _fields_=[(n,c.c_size_t) for n in ('offset','size','frames','channels','linked')]+[(n,c.c_uint16) for n in ('count','channel_count','id','last')]+[(n,c.c_uint8) for n in ('state','mode','first_segment','last_segment')]+[('frame',c.c_uint16)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;objects=base+4096;blob=base+0x400000;stack=base+0x1f00000;stop=stack+4096;u.mem_map(base,0x2000000)
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,n):u.mem_write(a,struct.pack('<I',n))
    def hook(uc,address,size,unused):
        if address!=0x424b50:return
        sp=uc.reg_read(UC_X86_REG_ESP);assert read(sp+4)==123 and read(sp+8)==0 and read(sp+12)==length
        uc.mem_write(blob,data[start:start+length]);uc.reg_write(UC_X86_REG_EAX,blob);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=NativeAssets(library).lib;fn=lib.messiah_3dx_object_animation;fn.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.POINTER(Animation)]
    stats=dict(files=0,objects=0,animations=0,keyframes=0,channels=0)
    absent=c.c_size_t(-1).value
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        start=view.geometry_end;length=struct.unpack_from('<I',data,40)[0]
        u.mem_write(base,data[:128]);put(base+60,objects if nm else 0)
        for i,m in enumerate(meshes):
            u.mem_write(objects+i*248,data[m.object_offset:m.object_offset+248]);put(objects+i*248+240,objects+(i+1)*248 if i+1<nm else 0)
        u.mem_write(stack,struct.pack('<III',stop,123,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41db90,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert u.reg_read(UC_X86_REG_EAX)==length
        for i,m in enumerate(meshes):
            out=Animation();result=fn(c.byref(view),i,1000000,c.byref(out));ptr=read(objects+i*248+228)
            if not struct.unpack_from('<I',data,m.object_offset+228)[0]:assert result==1 and ptr==0;continue
            assert result==0,(path.name,i,result)
            assert ptr==blob+out.offset-start
            original=u.mem_read(ptr,44)
            assert (out.state,out.mode,out.frame,out.id)==(original[0],original[2],struct.unpack_from('<H',original,16)[0],struct.unpack_from('<H',original,30)[0])
            assert (out.first_segment,out.last_segment,out.last)==(original[20],original[21],struct.unpack_from('<H',original,36)[0])
            assert read(ptr+24)==(0 if out.linked==absent else objects+out.linked*248)
            assert read(ptr+40)==blob+out.frames-start
            cursor=out.channels
            for j in range(out.count):
                frame=blob+out.frames-start+j*44;ref=struct.unpack_from('<I',data,out.frames+j*44+20)[0]
                assert read(frame+20)==(0 if ref==0xffffffff else objects+ref*248)
                if out.channel_count:
                    assert read(frame+40)==blob+cursor-start
                    descriptors=cursor;cursor+=out.channel_count*8
                    for k in range(out.channel_count):
                        assert read(blob+descriptors-start+k*8+4)==blob+cursor-start
                        cursor+=struct.unpack_from('<H',data,descriptors+k*8+2)[0]*4
            assert cursor==out.offset+out.size
            stats['animations']+=1;stats['keyframes']+=out.count;stats['channels']+=out.count*out.channel_count
        assert source.raw[:len(data)]==data
        stats['files']+=1;stats['objects']+=nm
    return dict(result='PASS',**stats,scope='Complete original41db90 with only bounded file-read hook. Per-object animation mapping, parent and keyframe references, channel/value spans and initial field changes. No playback or trigger execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
