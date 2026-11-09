"""Compare native camera view with complete original420820 and math helpers."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);camera=base;stack=base+32768;stop=base+49152
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_camera_view
    fn.argtypes=[c.c_void_p]*4;fn.restype=c.c_int
    planes=lib.messiah_particle_scene_planes
    planes.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.c_void_p]
    scene=base+4096;model=base+8192;clip=base+12288
    u.mem_write(scene+0x1c,struct.pack("<I",model));u.mem_write(model+0x70,struct.pack("<I",clip))
    projection_fn=lib.messiah_camera_projection
    projection_fn.argtypes=[c.c_float,c.c_int32,c.c_int32,c.c_void_p]
    camera_planes=lib.messiah_camera_planes
    camera_planes.argtypes=[c.c_float,c.c_float,c.c_void_p,c.c_void_p,c.c_void_p]
    visibility=lib.messiah_particle_visibility
    visibility.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.POINTER(c.c_int8)]
    visible_counts=[0,0]
    rng=random.Random(420820)
    for case in range(4096):
        origin=[rng.uniform(-10000,10000) for _ in range(3)]
        target=[rng.uniform(-10000,10000) for _ in range(3)]
        up=[rng.uniform(-1,1) for _ in range(3)]
        if case%8==0:up=[0,1,0]
        if case%16==0:target=origin[:]
        if case%32==1:origin=[0,0,0];target=up[:]
        if case%32==2:up=[0,0,0]
        inputs=[struct.pack('<3f',*v) for v in (origin,target,up)]
        before=bytearray([0xa5]*0x1f5)
        for offset,value in zip((0x40,0x64,0x88),inputs):before[offset:offset+12]=value
        u.mem_write(camera,bytes(before));u.mem_write(stack,struct.pack('<II',stop,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x420820,stop,count=3000);assert u.reg_read(UC_X86_REG_EIP)==stop
        after=bytes(u.mem_read(camera,len(before)));expected=after[0xb0:0xe0]
        out=c.create_string_buffer(48)
        assert fn(*(c.create_string_buffer(v) for v in inputs),out)==0
        assert out.raw==expected,(case,struct.unpack('<12f',out.raw),struct.unpack('<12f',expected))
        assert after[:0xb0]==before[:0xb0] and after[0xe0:]==before[0xe0:]
        # Feed the actual view rotation into secondary-scene plane construction.
        bounds=struct.pack('<4h',*(rng.randrange(-32768,32768) for _ in range(4)))
        input_angle=rng.uniform(1,89);width=rng.randrange(1,8193);height=rng.randrange(1,8193)
        u.mem_write(camera+0x10,struct.pack('<2i',width,height))
        u.mem_write(stack,struct.pack('<IfI',stop,input_angle,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x420ed0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        projection_out=c.create_string_buffer(16)
        assert projection_fn(input_angle,width,height,projection_out)==0
        assert projection_out.raw==bytes(u.mem_read(camera+0xa0,16)),('projection',case,struct.unpack('<4f',projection_out.raw),struct.unpack('<4f',bytes(u.mem_read(camera+0xa0,16))))
        angle_x,angle_y,projection,inverse=struct.unpack('<4f',projection_out.raw)
        u.mem_write(model+0x34,bounds);u.mem_write(camera+0xa8,struct.pack('<f',projection))
        u.mem_write(stack,struct.pack('<III',stop,camera,scene));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x47e040,stop,count=3000);assert u.reg_read(UC_X86_REG_EIP)==stop
        plane_out=c.create_string_buffer(64)
        assert planes(c.create_string_buffer(bounds),projection,out,c.create_string_buffer(inputs[0]),plane_out)==0
        assert plane_out.raw==bytes(u.mem_read(clip+0x4c,64)),('planes',case)
        # Generate all camera planes and use them in the current-scene consumer.
        angles=[angle_x,angle_y] if case%2 else [rng.uniform(-179,179) for _ in range(2)]
        if case%16==0:angles=[0,90]
        u.mem_write(camera+0xa0,struct.pack('<2f',*angles))
        u.mem_write(stack,struct.pack('<II',stop,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x481250,stop,count=3000);assert u.reg_read(UC_X86_REG_EIP)==stop
        cp=c.create_string_buffer(80)
        assert camera_planes(*angles,out,c.create_string_buffer(inputs[0]),cp)==0
        expected_planes=bytes(u.mem_read(camera+0xe0,80))
        alias_planes=c.create_string_buffer(out.raw+inputs[0]+bytes(20),80)
        assert camera_planes(*angles,alias_planes,c.byref(alias_planes,48),alias_planes)==0
        assert alias_planes.raw==expected_planes
        assert cp.raw==expected_planes,('camera planes',case,struct.unpack('<20f',cp.raw),struct.unpack('<20f',expected_planes))
        point=base+16384;radius=10.0
        pp=inputs[0] if case%3==0 else inputs[1] if case%3==1 else struct.pack('<3f',*(2*origin[i]-target[i] for i in range(3)))
        u.mem_write(point,pp);u.mem_write(stack,struct.pack('<3IfI',stop,0,point,radius,camera));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43ef60,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        visible=c.c_int8(-7)
        assert visibility(c.create_string_buffer(pp),radius,cp,None,c.byref(visible))==0
        assert visible.value==u.reg_read(UC_X86_REG_EAX)
        visible_counts[visible.value]+=1
        # All input vectors may overlap the output, which is staged natively.
        alias=c.create_string_buffer(b''.join(inputs)+bytes(12),48)
        assert fn(alias,c.byref(alias,12),c.byref(alias,24),alias)==0 and alias.raw==expected
    out=c.create_string_buffer(bytes([0x5a])*48,48);zero=c.create_string_buffer(12)
    bad=c.create_string_buffer(struct.pack('<3f',float('nan'),0,0))
    assert fn(bad,zero,zero,out)==-1 and out.raw==bytes([0x5a])*48
    assert fn(None,zero,zero,out)==-1 and out.raw==bytes([0x5a])*48
    cp=c.create_string_buffer(bytes([0x5a])*80,80)
    assert camera_planes(float('nan'),1,out,zero,cp)==-1 and cp.raw==bytes([0x5a])*80
    assert camera_planes(1,1,None,zero,cp)==-1 and cp.raw==bytes([0x5a])*80
    projection_out=c.create_string_buffer(bytes([0x5a])*16,16)
    for a,w,h in [(45,0,480),(45,640,-1),(float('nan'),640,480),(90,640,480),(3e38,640,480)]:
        assert projection_fn(a,w,h,projection_out)==-1 and projection_out.raw==bytes([0x5a])*16
    return dict(result='PASS',cases=4096,visibility_counts=visible_counts,scope='Complete original420820 without hooks; all48 view bytes exact and surrounding camera bytes preserved. Finite positions/targets/up, zero direction, parallel/zero up and native alias/error atomicity. Generated camera rotation also feeds original/native47e040 with all64 plane bytes exact. Original420ed0 projection matches all16 bytes for positive dimensions/angles1..89; generated projection feeds scene planes and half of camera-plane cases. Original481250 camera planes also match all80 bytes and original43ef60 visibility agrees. No actual game camera target selection or follow update.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
