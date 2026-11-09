"""Compare ordered registry creation/ticks/removal with the original linked list."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_light_update import Runtime
from check_light_evaluate import Light,Workspace
from check_light_accumulate import Light as Prepared
from check_light_project import Projection
class Entry(c.Structure):
    _fields_=[('runtime',Runtime),('template_index',c.c_size_t),('id',c.c_uint32)]
class Registry(c.Structure):
    _fields_=[('entries',c.POINTER(Entry)),('count',c.c_size_t),('capacity',c.c_size_t),('random',c.c_uint32*3)]
class Owner(c.Structure):
    _fields_=[('owner',c.c_uint32),('enabled',c.c_uint8),('loaded',c.c_uint8)]
class Stats(c.Structure):
    _fields_=[('visited',c.c_size_t),('eligible',c.c_size_t),('removed',c.c_size_t)]
def check(cmp,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,131072);templates_ptr=base+8192;heap=base+16384;stack=base+100000;stop=stack+4096;alloc=stop+16;free=stop+32
    u.mem_write(stop,b'\xdb\xe3');u.mem_write(0x4fda64,struct.pack('<I',alloc));u.mem_write(0x4fda6c,struct.pack('<I',free))
    allocated=0;freed=[]
    def hook(uc,address,size,unused):
        nonlocal allocated
        if address not in (alloc,free):return
        sp=uc.reg_read(UC_X86_REG_ESP);ret,arg=struct.unpack('<2I',uc.mem_read(sp,8))
        if address==alloc:
            assert arg==428;uc.reg_write(UC_X86_REG_EAX,heap+512*allocated);allocated+=1
        else:freed.append((arg-heap)//512+1)
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=c.CDLL(str(library.resolve()));insert=lib.messiah_light_insert;tick=lib.messiah_light_tick
    insert.argtypes=[c.POINTER(Registry),c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint32,c.c_uint32,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_float,c.c_size_t]
    tick.argtypes=[c.POINTER(Registry),c.c_void_p,c.c_size_t,c.POINTER(Owner),c.c_size_t,c.POINTER(Entry),c.c_size_t,c.c_size_t,c.POINTER(Stats)]
    evaluate=lib.messiah_light_registry_evaluate
    evaluate.argtypes=[c.POINTER(Registry),c.c_uint32,c.POINTER(c.c_float),c.c_float,c.POINTER(c.c_float),c.c_float,c.c_size_t,c.POINTER(Light),c.c_size_t,c.POINTER(Workspace),c.POINTER(c.c_float)]
    data=cmp.read_bytes();h=struct.unpack_from('<11I',data);offset=44+h[0]*264+h[1]*516;original_templates=data[offset:offset+h[2]*103]
    rng=random.Random(0x4cdf00);removed_total=visited_total=0
    def run(address,args):
        u.mem_write(stack,args);u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(stop,stop+2,count=1);u.emu_start(address,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
    for case in range(1024):
        templates=bytearray(original_templates)
        for i in range(h[2]):struct.pack_into('<I',templates,i*103+94,rng.randrange(1,6))
        source=c.create_string_buffer(bytes(templates));u.mem_write(templates_ptr,bytes(templates));u.mem_write(0x7fe938,struct.pack('<I',h[2]));u.mem_write(0x7fe8b8,struct.pack('<32I',*[templates_ptr+i*103 for i in range(32)]))
        entries=(Entry*12)();scratch=(Entry*12)();registry=Registry(entries,0,12,(c.c_uint32*3)(*[rng.getrandbits(32) for _ in range(3)]));owners=(Owner*3)(*[Owner(i+1,1,1) for i in range(3)])
        packed=(Light*12)();prepared=(Prepared*12)();indices=(c.c_size_t*12)();workspace=Workspace(prepared,indices,12,Projection())
        allocated=0;u.mem_write(0x7febbc,bytes(4));u.mem_write(0x4f70f4,bytes(registry.random))
        for i in range(rng.randrange(13)):
            index=rng.randrange(32);owner=rng.randrange(4);xyz=(c.c_float*3)(*[rng.uniform(-100,100) for _ in range(3)]);color=(c.c_float*4)(*[rng.uniform(0,255) for _ in range(4)]);direction=(c.c_float*3)(0,0,1);radius=c.c_float(rng.uniform(100,1000)).value
            u.mem_write(base+1024,bytes(xyz));u.mem_write(base+1056,bytes(color));u.mem_write(base+1088,bytes(direction))
            run(0x4cdd70,struct.pack('<6If',stop,base+owner*64 if owner else 0,index,base+1024,base+1056,base+1088,radius))
            assert not insert(c.byref(registry),source,len(templates),index,i+1,owner,xyz,color,direction,radius,1000)
            assert [entries[j].id for j in range(registry.count)]==list(range(i+1,0,-1))
        for step in range(6):
            for o in owners:
                o.enabled=rng.randrange(2);o.loaded=rng.randrange(2);u.mem_write(base+o.owner*64+22,bytes([o.enabled,o.loaded]))
            freed.clear();run(0x4ce870,struct.pack('<I',stop));stats=Stats()
            assert not tick(c.byref(registry),source,len(templates),owners,3,scratch,12,1000,c.byref(stats)),(case,step)
            active,total=struct.unpack('<2I',u.mem_read(0x7fe8b0,8));assert stats.eligible==active and stats.visited==total and stats.removed==len(freed)
            order=[];ptr=struct.unpack('<I',u.mem_read(0x7febbc,4))[0]
            while ptr:
                order.append((ptr-heap)//512+1);ptr=struct.unpack('<I',u.mem_read(ptr+0x1a8,4))[0];assert len(order)<=12
            assert [entries[j].id for j in range(registry.count)]==order
            assert bytes(registry.random)==bytes(u.mem_read(0x4f70f4,12))
            for j,id in enumerate(order):
                r=entries[j].runtime;result=bytes(u.mem_read(heap+(id-1)*512,428))
                fields=[(bytes(r.light.position),12),(bytes(r.light.prepared.color),24),(bytes(r.light.direction),0x11c),(struct.pack('<f',r.phase),8),
                        (struct.pack('<4f',r.light.prepared.extent,r.base_radius,r.light.prepared.radius,r.light.prepared.radius_squared),0x184),(struct.pack('<f',r.light.prepared.inverse_squared),0x194),(struct.pack('<I',r.remaining),0x19c)]
                for value,at in fields:assert value==result[at:at+len(value)],(case,step,id,hex(at))
            matrix=(c.c_float*12)(1,0,0,0,1,0,0,0,1,0,0,0)
            query=(c.c_float*3)(rng.uniform(-100,100),rng.uniform(-100,100),rng.uniform(1,100))
            query_owner=rng.randrange(4);camera=base+2048;queryptr=camera+256;outptr=queryptr+32
            u.mem_write(camera+0xb0,bytes(matrix));u.mem_write(camera+0xa8,struct.pack('<f',128));u.mem_write(queryptr,bytes(query))
            run(0x4ce3c0,struct.pack('<5If',stop,camera,base+query_owner*64 if query_owner else 0,queryptr,outptr,10))
            out=(c.c_float*3)();rng_before=bytes(registry.random)
            assert not evaluate(c.byref(registry),query_owner,query,10,matrix,128,1000,packed,12,c.byref(workspace),out)
            assert bytes(out)==bytes(u.mem_read(outptr,12)),(case,step,'evaluation')
            assert bytes(registry.random)==rng_before
            for j,id in enumerate(order):
                p=entries[j].runtime.light.prepared;result=bytes(u.mem_read(heap+(id-1)*512,428))
                assert bytes(p.projected)==result[0xa4:0xb0]+result[0xcc:0xd4]+result[0xd8:0xdc]
                assert bytes(p.planes)==result[0x164:0x184]
            removed_total+=stats.removed;visited_total+=stats.visited
    return dict(result='PASS',worlds=1024,ticks=6144,evaluations=6144,visited=visited_total,removed=removed_total,scope='Real constructor4cdd70, update4ce870, removal4cdf00 and RNG; only allocation/free hooks. Prepend order, surviving state/order, owner gates, counters and RNG exact over successive ticks; full4ce3c0 evaluation outputs and preparation caches compared after every tick. Native registry not yet attached to live game world.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('cmp',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.cmp,a.exe,a.library),indent=2))
