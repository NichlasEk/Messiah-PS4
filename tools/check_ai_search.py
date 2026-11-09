"""Compare 4b7ab0 perception policy; angle, visibility and logging are isolated hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_ai_update import AI
class Actor(c.Structure):
    _fields_=[('ai',c.POINTER(AI)),('position',c.c_float*3),('sight_point',c.c_float*3),('flags',c.c_uint32),('state',c.c_uint32),('scene',c.c_size_t),('body_radius',c.c_uint16),('object_range',c.c_uint16),('category',c.c_uint8),('sight_bone',c.c_uint8),('has_sight_point',c.c_uint8),('has_action',c.c_uint8),('action_noise',c.c_uint8)]
class Contact(c.Structure):
    _fields_=[('actor',c.c_size_t),('kind',c.c_uint8)]
class Result(c.Structure):
    _fields_=[('contacts',Contact*20),('count',c.c_size_t),('elapsed',c.c_uint32),('flags',c.c_uint8),('previous_flags',c.c_uint8)]
Angle=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint8,c.POINTER(c.c_int32))
Blocked=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(c.c_int))
Ray=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.c_int32,c.POINTER(c.c_float),c.POINTER(c.c_float),c.POINTER(c.c_int))
class Services(c.Structure):
    _fields_=[('context',c.c_void_p),('angle',Angle),('ai_blocked',Blocked),('object_blocked',Ray)]
def check(exe,library,real_angle=False,real_visibility=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x200000);stack=base+0x180000;stop=stack+4096
    addr=lambda i:base+i*8192
    read32=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    put32=lambda a,v:u.mem_write(a,struct.pack('<I',v&0xffffffff))
    maximum=c.c_size_t(-1).value
    native_log=[];original_log=[]
    @Angle
    def angle(ctx,own,i,bone,out):
        native_log.append(('angle',own,i,bone))
        if real_angle:return sight(world[own].position,world[i].position,rotations[own],out)
        out[0]=angles[i];return 0
    @Blocked
    def blocked(ctx,own,i,out):
        native_log.append(('ai',own,i))
        if real_visibility:return visibility(c.byref(world[own]),c.byref(world[i]),c.byref(services),out)
        out[0]=blocks[i];return 0
    @Ray
    def ray(ctx,scene,kind,start,end,out):
        native_log.append(('ray',scene,kind,tuple(start[j] for j in range(3)),tuple(end[j] for j in range(3))))
        out[0]=ray_block;return 0
    services=Services(None,angle,blocked,ray)
    def hook(uc,address,size,unused):
        if address not in (0x4248f0,0x4478f0,0x4b8e60,0x42b0d0):return
        sp=uc.reg_read(UC_X86_REG_ESP);value=0
        if address in (0x4478f0,0x4b8e60):
            own=(read32(sp+4)-base)//8192;i=(read32(sp+8)-base)//8192
            if address==0x4478f0:
                original_log.append(('angle',own,i,read32(sp+12)))
                if real_angle:return
                value=angles[i]
            else:
                original_log.append(('ai',own,i))
                if real_visibility:return
                value=blocks[i];put32(0x5b1930,0)
        elif address==0x42b0d0:
            scene=read32(sp+8);start=struct.unpack('<3f',u.mem_read(read32(sp+12),12));end=struct.unpack('<3f',u.mem_read(read32(sp+16),12))
            assert read32(sp+20)==0 and read32(sp+24)==1
            original_log.append(('ray',scene if scene else maximum,read32(0x5b1930),start,end));put32(read32(sp+32),ray_block)
        uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_EIP,read32(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_ai_search
    visibility=lib.messiah_ai_visibility
    visibility.argtypes=[c.POINTER(Actor),c.POINTER(Actor),c.POINTER(Services),c.POINTER(c.c_int)]
    sight=lib.messiah_ai_sight_angle
    sight.argtypes=[c.POINTER(c.c_float)]*3+[c.POINTER(c.c_int32)]
    fn.argtypes=[c.POINTER(Actor),c.c_size_t,c.POINTER(c.c_size_t),c.c_size_t,c.POINTER(c.c_size_t),c.c_size_t,c.c_size_t,c.c_size_t,c.c_size_t,c.c_int32,c.c_size_t,c.POINTER(Services),c.POINTER(c.c_uint8),c.POINTER(c.c_uint8),c.POINTER(Result)]
    rng=random.Random(0x4b7ab0);contacts=0;full=0;kinds=[0,0,0];calls={'angle':0,'ai':0,'ray':0}
    for case in range(2048):
        n=rng.randrange(2,45);na=rng.randrange(1,n+1);world=(Actor*n)();ais=(AI*n)();angles=[];blocks=[];rotations=[];ray_block=rng.randrange(2)
        parent=rng.choice([maximum,maximum,rng.randrange(n)]);target=rng.choice([maximum,maximum,rng.randrange(n)])
        interval=rng.randrange(-2147483648,2147483648)
        for i in range(n):
            a=addr(i);buf=bytearray(8192);ai=bytearray(444);h=2048;model=4096;bone=5000
            def p(off,fmt,*v):struct.pack_into('<'+fmt,buf,off,*v)
            def r(off,fmt,*v):struct.pack_into('<'+fmt,ai,off,*v)
            r(0,'I',rng.choice([i,i,0]));r(4,'I',rng.choice([14,14,14,0x100000]));r(0x18,'I',rng.getrandbits(32))
            r(0xac,'h',rng.choice([-1,0,45,90,180,32767]));r(0xb1,'B',rng.choice([0,0,20,100,255]));r(0xb3,'B',rng.randrange(256));r(0xb4,'H',rng.choice([0,1,10,100,1000,65535]));r(0x18f,'B',rng.randrange(256))
            for off in (0x160,0x164,0x168):r(off,'I',rng.choice([0,1,2,3,0x80000000,0x80000003,rng.getrandbits(32)]))
            world[i].ai=c.pointer(ais[i]) if i<na else c.POINTER(AI)();ais[i].valid=1
            c.memmove(c.addressof(ais[i]),bytes(ai),444)
            scale=rng.choice([0,1,10,100,10000]);pos=[rng.uniform(-scale,scale) for _ in range(3)]
            # Include strict range boundaries and degenerate positions.
            if case%8==0:pos=[float(i%3),0,0]
            world[i].position[:]=pos;world[i].sight_point[:]=[float(i),float(i+1),float(i+2)]
            world[i].flags=rng.choice([0,0x4000,0x10000000,0x10004000]);world[i].state=rng.choice([0,0,0,0x100]);world[i].scene=rng.choice([0x2000,0x3000])
            world[i].body_radius=rng.choice([0,1,30,65535]);world[i].object_range=rng.choice([0,1,10,100,65535]);world[i].category=rng.choice([0,17,18,19,255]);world[i].sight_bone=rng.randrange(2);world[i].has_sight_point=rng.randrange(2);world[i].has_action=rng.randrange(2);world[i].action_noise=rng.choice([0,20,100,101,255])
            angles.append(rng.choice([-2147483648,-180,-90,-45,0,44,45,89,90,180,2147483647]));blocks.append(rng.randrange(2))
            p(0x10,'I',a+model);p(0x14,'I',a+h);p(0x18,'3f',*world[i].position);p(0x160,'I',a+3072 if world[i].has_action else 0);p(3077,'B',world[i].action_noise)
            p(0x188,'I',world[i].flags);p(0x194,'I',world[i].state);p(0x19c,'H',world[i].body_radius);p(0x234,'I',world[i].scene);p(0x258,'I',a+1024 if i<na else 0)
            p(h+0xd,'B',world[i].category);p(h+0x100,'H',world[i].object_range);p(h+0x118,'B',world[i].sight_bone);p(model+0x5c,'I',a+bone if world[i].has_sight_point else 0);p(bone+48*world[i].sight_bone+36,'3f',*world[i].sight_point)
            rotation=(c.c_float*12)(*[rng.uniform(-1,1) for _ in range(12)]) if real_angle else (c.c_float*12)()
            rotations.append(rotation);buf[0x78:0x78+48]=bytes(rotation)
            buf[1024:1024+444]=ai;u.mem_write(a,bytes(buf))
        ai_order=list(range(na));obj_order=list(range(na,n));rng.shuffle(ai_order);rng.shuffle(obj_order)
        for order,global_addr in ((ai_order,0x5d25b4),(obj_order,0x5d25b0)):
            put32(global_addr,addr(order[0]) if order else 0)
            for j,i in enumerate(order):put32(addr(i)+0x270,addr(order[j+1]) if j+1<len(order) else 0)
        put32(base+0x268,0 if parent==maximum else addr(parent));put32(base+1024+0x1c,0 if target==maximum else addr(target))
        u.mem_write(stack,struct.pack('<III',stop,base,interval&0xffffffff));u.reg_write(UC_X86_REG_ESP,stack)
        original_log.clear();native_log.clear();u.emu_start(0x4b7ab0,stop,count=100000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        out=Result();scratch=(c.c_uint8*n)();seen=(c.c_uint8*n)();before=bytes(ais)
        assert fn(world,n,(c.c_size_t*na)(*ai_order),na,(c.c_size_t*len(obj_order))(*obj_order),len(obj_order),0,parent,target,interval,n*4,c.byref(services),scratch,seen,c.byref(out))==0
        assert bytes(ais)==before
        expected_count=read32(base+1024+0xb8)
        expected=[((read32(base+1024+0xbc+8*j)-base)//8192,u.mem_read(base+1024+0xc0+8*j,1)[0]) for j in range(expected_count)]
        actual=[(out.contacts[j].actor,out.contacts[j].kind) for j in range(out.count)]
        assert actual==expected,(case,actual,expected)
        assert (out.flags,out.previous_flags,out.elapsed)==(u.mem_read(base+1024+0xb2,1)[0],u.mem_read(base+1024+0xb3,1)[0],read32(base+1024+0x18)),case
        assert list(seen)==[u.mem_read(addr(i)+1024+0x18f,1)[0] if i<na else 0 for i in range(n)],case
        assert native_log==original_log,(case,native_log,original_log)
        assert read32(0x5b1930)==0
        contacts+=out.count;full+=out.count==20
        for _,kind in actual:kinds[kind]+=1
        for event in native_log:calls[event[0]]+=1
    return dict(result='PASS',cases=2048,contacts=contacts,full_lists=full,kinds=kinds,calls=calls,real_visibility=real_visibility,real_angle=real_angle,scope=('Real4478f0 used without substitution. ' if real_angle else '')+'Complete4b7ab0 policy with controlled AIvisibility4b8e60, ray42b0d0 and logging; angle substituted unless real_angle. 4b8e60 substituted unless real_visibility; ray service and live world integration are NOT validated here.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);p.add_argument('--real-angle',action='store_true');p.add_argument('--real-visibility',action='store_true');a=p.parse_args();print(json.dumps(check(a.exe,a.library,a.real_angle,a.real_visibility),indent=2))
