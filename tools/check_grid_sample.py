"""Byte-exact comparison of original grid sampling before gains/dynamic light."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_3dx_grid import Grid
from native_assets import View

class Light(c.Structure):
    _fields_=[('gain',c.c_float*3),('contribution',c.c_float*3),('maximum',c.c_float),('last_below_maximum',c.c_float)]
Refresh=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(c.c_float),c.c_float,c.POINTER(c.c_float))

def check(exe,library,lighting=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x200000);point=base+4096;output=point+32;cells=base+8192;stack=base+0x1f0000;reset=stack+4096
    u.mem_write(reset,b'\xdb\xe3')
    fn=c.CDLL(str(library.resolve())).messiah_3dx_grid_sample
    fn.argtypes=[c.POINTER(View),c.POINTER(Grid),c.POINTER(c.c_float),c.POINTER(c.c_float)]
    if lighting:
        fn=c.CDLL(str(library.resolve())).messiah_3dx_grid_light
        fn.argtypes=[c.POINTER(View),c.POINTER(Grid),c.POINTER(c.c_float),c.c_float,c.c_int,Refresh,c.c_void_p,c.POINTER(Light),c.POINTER(c.c_float)]
    native_calls=original_calls=0
    native_arguments=[]
    @Refresh
    def refresh(context,position,radius,out):
        nonlocal native_calls
        native_arguments.append((context,radius,bytes((c.c_float*3)(*position[:3]))))
        for i in range(3):out[i]=dynamic[i]
        native_calls+=1
        return 0
    def hook(uc,address,size,unused):
        nonlocal original_calls
        if address!=0x4ce3c0:return
        sp=uc.reg_read(UC_X86_REG_ESP)
        ret,ctx,zero,pos,dest,radius=struct.unpack('<6I',uc.mem_read(sp,24))
        assert ctx==123 and zero==0 and pos==point and dest==0x5d2b40 and radius==0x41880000
        uc.mem_write(dest,bytes(dynamic));original_calls+=1
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    if lighting:u.hook_add(UC_HOOK_CODE,hook)
    rng=random.Random(0x46bd6c)
    for case in range(8192):
        grid=Grid();grid.parameter=rng.choice([1,3,128,256,1000]);grid.count=1
        for i in range(3):
            grid.dimensions[i]=rng.randrange(2,12);grid.count*=grid.dimensions[i];grid.origin[i]=rng.uniform(-20000,20000)
        xyz=(c.c_float*3)(*[grid.origin[i]+grid.parameter*rng.choice([-1,0,grid.dimensions[i]-1,grid.dimensions[i],rng.uniform(0,grid.dimensions[i])]) for i in range(3)])
        data=(bytes([rng.randrange(256)]*4)*grid.count if case%4==0 else
              bytes([0,127,255,255])*grid.count if case%4==1 else rng.randbytes(grid.count*4))
        source=c.create_string_buffer(data);view=View(data=c.addressof(source),size=len(data))
        u.mem_write(base,bytes(grid.origin)+struct.pack('<I3II',grid.parameter,*grid.dimensions,cells));u.mem_write(point,bytes(xyz));u.mem_write(cells,data)
        state=Light();do_refresh=case%2
        for i in range(3):
            state.gain[i]=rng.choice([0,1,2,rng.uniform(-1,4)])
            state.contribution[i]=rng.uniform(-128,512)
        state.maximum=rng.uniform(-100,1500);state.last_below_maximum=rng.uniform(-500,100)
        dynamic=(c.c_float*3)(*[rng.uniform(-128,512) for _ in range(3)])
        u.mem_write(0x4f7508,bytes(state.gain));u.mem_write(0x5d2b40,bytes(state.contribution))
        u.mem_write(0x5d31f0,struct.pack('<2f',state.maximum,state.last_below_maximum))
        u.mem_write(stack,struct.pack('<7I',reset,123,point,base,output,0x41880000,do_refresh if lighting else 0));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(reset,reset+2,count=1);u.emu_start(0x46b630,reset if lighting else 0x46bd6c,count=2000)
        out=(c.c_float*3)()
        if lighting:
            assert not fn(c.byref(view),c.byref(grid),xyz,17,do_refresh,refresh,123,c.byref(state),out)
            if do_refresh:assert native_arguments[-1]==(123,17,bytes(xyz))
            assert bytes(state.contribution)==bytes(u.mem_read(0x5d2b40,12))
            assert struct.pack('<2f',state.maximum,state.last_below_maximum)==bytes(u.mem_read(0x5d31f0,8)),case
        else:assert not fn(c.byref(view),c.byref(grid),xyz,out)
        expected=bytes(u.mem_read(output,12))
        assert bytes(out)==expected,(case,list(out),struct.unpack('<3f',expected),list(xyz))
    assert native_calls==original_calls==(4096 if lighting else 0)
    return dict(dynamic_calls=original_calls,result='PASS',cases=8192,scope='Full46b630 outputs and globals byte-exact; only dynamic service4ce3c0 hooked.' if lighting else 'Original46b630..46bd6c without hooks; three float outputs byte-exact. Excludes gains, dynamic light and saturation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);p.add_argument('--lighting',action='store_true');a=p.parse_args();print(json.dumps(check(a.exe,a.library,a.lighting),indent=2))
