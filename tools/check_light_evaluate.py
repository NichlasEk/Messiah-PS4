"""Compare full dynamic light evaluation and retained preparation caches."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_accumulate import Light as Prepared
from check_light_project import Projection
from check_grid_sample import Light as GridState,Refresh
from check_3dx_grid import Grid
from native_assets import View
class Light(c.Structure):
    _fields_=[('owner',c.c_uint32),('position',c.c_float*3),('direction',c.c_float*3),('prepared',Prepared)]
class Workspace(c.Structure):
    _fields_=[('prepared',c.POINTER(Prepared)),('indices',c.POINTER(c.c_size_t)),('capacity',c.c_size_t),('point',Projection)]
class RefreshContext(c.Structure):
    _fields_=[('lights',c.POINTER(Light)),('count',c.c_size_t),('matrix',c.POINTER(c.c_float)),('projection',c.c_float),('budget',c.c_size_t),('workspace',c.POINTER(Workspace))]
def check(exe,library,grid_mode=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);point=base+1024;output=point+64;records=base+4096;stack=base+32768;stop=stack+4096
    u.mem_write(stop,b'\xdb\xe3')
    dynamic_point=None
    def hook(uc,address,size,unused):
        nonlocal dynamic_point
        if grid_mode and address==0x4ce3c0:
            dynamic_point=uc.reg_read(UC_X86_REG_ESP)-0x54
            uc.mem_write(dynamic_point,bytes(seed))
            return # Seed undefined scratch only; run actual dynamic routine.
        if address!=0x4248f0:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_light_evaluate
    fn.argtypes=[c.POINTER(Light),c.c_size_t,c.c_uint32,c.POINTER(c.c_float),c.c_float,c.POINTER(c.c_float),c.c_float,c.c_size_t,c.POINTER(Workspace),c.POINTER(c.c_float)]
    lib=c.CDLL(str(library.resolve()))
    grid_fn=lib.messiah_3dx_grid_light
    grid_fn.argtypes=[c.POINTER(View),c.POINTER(Grid),c.POINTER(c.c_float),c.c_float,c.c_int,Refresh,c.c_void_p,c.POINTER(GridState),c.POINTER(c.c_float)]
    refresh=Refresh(('messiah_light_refresh',lib))
    rng=random.Random(0x4ce3c0);clamped=0;zero_depth=0
    for case in range(4096):
        count=rng.randrange(17);lights=(Light*count)();scratch=(Prepared*16)();indices=(c.c_size_t*16)()
        workspace=Workspace(scratch,indices,16,Projection())
        for i,l in enumerate(lights):
            l.owner=rng.randrange(4)
            for j in range(3):l.position[j]=rng.uniform(-10,10);l.direction[j]=rng.uniform(-1,1)
            p=l.prepared;p.flags=rng.choice([8,10,16,18,9,11,24,26,25,27])
            p.radius=rng.uniform(1,30);p.radius_squared=p.radius*p.radius;p.inverse_squared=1/p.radius_squared;p.extent=rng.uniform(1,30)
            for j in range(3):p.color[j]=rng.uniform(-100,300)
            for j in range(2):p.projected.screen[j]=rng.uniform(-10,10)
            p.projected.scale=rng.uniform(-2,2)
            data=bytearray(512);struct.pack_into('<2I',data,0,l.owner,p.flags);data[12:24]=bytes(l.position);data[24:36]=bytes(p.color)
            data[0x11c:0x128]=bytes(l.direction);data[0xcc:0xd4]=bytes(p.projected.screen);struct.pack_into('<f',data,0xd8,p.projected.scale)
            struct.pack_into('<f',data,0x184,p.extent);struct.pack_into('<3f',data,0x18c,p.radius,p.radius_squared,p.inverse_squared)
            struct.pack_into('<I',data,0x1a8,records+(i+1)*512 if i+1<count else 0);u.mem_write(records+i*512,bytes(data))
        u.mem_write(0x7febbc,struct.pack('<I',records if count else 0))
        if grid_mode:
            grid=Grid(count=8,parameter=40,dimensions=(c.c_uint32*3)(2,2,2),origin=(c.c_float*3)(-20,-20,-20))
            cells=rng.randbytes(32);source=c.create_string_buffer(cells);view=View(data=c.addressof(source),size=32)
            gridptr=base+2048;cellptr=gridptr+128
            u.mem_write(gridptr,bytes(grid.origin)+struct.pack('<I3II',40,2,2,2,cellptr));u.mem_write(cellptr,cells)
            state=GridState(gain=(c.c_float*3)(*[rng.uniform(.25,3) for _ in range(3)]),contribution=(c.c_float*3)(0,0,0),maximum=100,last_below_maximum=50)
            u.mem_write(0x4f7508,bytes(state.gain));u.mem_write(0x5d2b40,bytes(state.contribution));u.mem_write(0x5d31f0,struct.pack('<2f',state.maximum,state.last_below_maximum))
        for step in range(2):
            xyz=(c.c_float*3)(*[rng.uniform(-10,10) for _ in range(3)])
            matrix=(c.c_float*12)(*[rng.uniform(-1,1) for _ in range(12)])
            if step==1 and case%4==0:
                for j in [2,5,8,11]:matrix[j]=0
                zero_depth+=1
            projection=c.c_float(rng.uniform(1,30)).value;radius=c.c_float(rng.uniform(0,10)).value;owner=rng.randrange(4)
            u.mem_write(base+0xb0,bytes(matrix));u.mem_write(base+0xa8,struct.pack('<f',projection));u.mem_write(point,bytes(xyz))
            # Explicitly seed original uninitialized projection scratch for zero-Z.
            seed=bytearray(56);seed[40:48]=bytes(workspace.point.screen);struct.pack_into('<f',seed,52,workspace.point.scale)
            do_refresh=step==0 or case%2==0
            if grid_mode:
                u.mem_write(stack,struct.pack('<5IfI',stop,base,point,gridptr,output,radius,int(do_refresh)))
            else:
                u.mem_write(stack-0x54,bytes(seed));u.mem_write(stack,struct.pack('<5If',stop,base,owner,point,output,radius))
            u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(stop,stop+2,count=1);u.emu_start(0x46b630 if grid_mode else 0x4ce3c0,stop,count=30000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            out=(c.c_float*3)()
            if grid_mode:
                context=RefreshContext(lights,count,matrix,projection,count,c.pointer(workspace))
                assert not grid_fn(c.byref(view),c.byref(grid),xyz,radius,do_refresh,refresh,c.byref(context),c.byref(state),out)
                assert bytes(state.contribution)==bytes(u.mem_read(0x5d2b40,12))
                assert struct.pack('<2f',state.maximum,state.last_below_maximum)==bytes(u.mem_read(0x5d31f0,8))
            else:assert not fn(lights,count,owner,xyz,radius,matrix,projection,count,c.byref(workspace),out)
            assert bytes(out)==bytes(u.mem_read(output,12)),(case,step,list(out),struct.unpack('<3f',u.mem_read(output,12)))
            if not grid_mode or do_refresh:
                query=bytes(u.mem_read(dynamic_point if grid_mode else stack-0x54,56))
                assert bytes(workspace.point)==query[:12]+query[40:48]+query[52:56]
            for i,l in enumerate(lights):
                data=bytes(u.mem_read(records+i*512,512));p=l.prepared
                assert bytes(p.projected)==data[0xa4:0xb0]+data[0xcc:0xd4]+data[0xd8:0xdc],(case,step,i)
                assert bytes(p.planes)==data[0x164:0x184],(case,step,i)
            clamped+=any(v in (0,255) for v in out)
    return dict(result='PASS',worlds=4096,queries=8192,zero_depth_queries=zero_depth,clamped_queries=clamped,scope=('Complete46b630 with native grid refresh adapter; real dynamic callees, cached/noncached branches, output/global/cache equality. ' if grid_mode else '')+'Complete4ce3c0 and all selection/projection/spotlight/accumulation callees; only log stubbed. Output and retained preparation caches byte-exact over successive calls. Explicit original stack seed for undefined zero-Z scratch.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);p.add_argument('--grid',action='store_true');a=p.parse_args();print(json.dumps(check(a.exe,a.library,a.grid),indent=2))
