"""Compare composed scene contacts/camera against full4400b0 and real43f720."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_trigger_scene import Scene,Resource
from check_object_queue import Entry,Queue
class Bindings(c.Structure):
    _fields_=[("queue",c.POINTER(Queue)),("owner",c.c_uint64),("objects",c.POINTER(c.c_uint64)),("count",c.c_size_t)]
from check_trigger_contact import Actor,Contact
from check_trigger_pass import Node,Pass
from check_trigger_activation import Animation,Link
from check_3dx_triggers import Trigger
from check_trigger_camera_nearest import Point
from check_trigger_camera import Controls
class Report(c.Structure):
    _fields_=[('visited',c.c_size_t),('hits',c.c_size_t),('stopped',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;scene=actor+4096;table=actor+8192;camera=actor+16384;objectptr=actor+20000;animptr=actor+21000;pointptr=actor+22000;stack=actor+32768;stop=actor+60000
    u.mem_map(actor,65536);u.mem_write(stop+16,b'\xdb\xe3')
    def put(a,v):u.mem_write(a,struct.pack('<I',v))
    def read(a):return struct.unpack('<I',u.mem_read(a,4))[0]
    def hook(uc,address,size,data):
        if address==stop+32:
            sp=uc.reg_read(UC_X86_REG_ESP);assert read(sp+4)==28
            uc.reg_write(UC_X86_REG_EAX,actor+26000);u.mem_write(actor+26000,b'\xa5'*28)
            uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
        if address==0x4248f0:
            sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_scene_check_objects
    fn.argtypes=[c.POINTER(Scene),c.POINTER(Actor),c.POINTER(Pass),c.POINTER(Controls),c.POINTER(c.c_float),c.c_size_t,c.POINTER(Report),c.POINTER(Bindings)]
    queued_cases=0
    rng=random.Random(440035);absent=c.c_size_t(-1).value
    for case in range(8192):
        n=case%7;nodes=(Node*n)();contacts=(Contact*n)();records=(Trigger*n)();links=(Link*n)();animations=(Animation*1)(Animation(case%2,0,0));present=(c.c_uint8*1)(1)
        points=(Point*2)(Point((c.c_float*3)(1,2,3),1),Point((c.c_float*3)(-4,5,6),absent));nc=2 if case%3==0 else 0
        source=c.create_string_buffer(n*68);s=Scene();s.source.data=c.addressof(source);s.count=n;s.mesh_count=1;s.camera_count=nc;s.nodes=nodes;s.contacts=contacts;s.records=records;s.links=links;s.animations=animations;resources=(Resource*1)();resources[0].id=rng.choice([0,1,65535]);s.resources=resources;s.present=present;s.cameras=points
        a=Actor();a.position[:]=[rng.uniform(-2,2) for _ in range(3)];a.offset[:]=[0,0,0];a.facing[:]=[rng.choice([-1,0,0.59999996,0.6,0.6000001,1]),0,0];a.radius=1;a.player=case%2;a.core=rng.getrandbits(32);a.flags=rng.getrandbits(32)
        if case%2:
            a.facing[:]=[rng.uniform(-1,1) for _ in range(3)]
        state=Pass(0,rng.choice([1,2,3]),rng.choice(list(range(n))+[absent]),123.5,-456.5)
        controls=Controls(0,case%5==0,case%11==0,nc);target=(c.c_float*3)(7,8,9)
        for i in range(n):
            flags=rng.choice([0,2,8,0x10,0x808,0x1008,0x4008,0x40,0x840,1,0x801,0x1001,0x4001,0x55,0x201,4,0x804,0x1004,0x4004,0x204,0x2004,0x54])
            nodes[i]=Node(i+1 if i+1<n else absent,rng.getrandbits(16),flags,rng.choice([0,-3,17]),rng.choice([0,65535,19]))
            contacts[i].position[:]=[rng.uniform(-2,2) for _ in range(3)];contacts[i].direction[:]=[1,0,0];contacts[i].radius=2
            if case%2: contacts[i].direction[:]=[rng.uniform(-1,1) for _ in range(3)]
            records[i].mesh=0;records[i].record_offset=i*68;binding=rng.choice([0,0,1,2]);links[i]=Link(0 if binding==0 else absent,binding!=2)
            if flags&2: links[i]=Link(0,1) # valid original chain nodes need a mesh
            distance=rng.choice([0,-7,8]);height=rng.choice([0,-9,10,1,-1]);struct.pack_into('<hh',source,i*68+44,distance,height)
            p=table+i*68;u.mem_write(p+12,bytes(contacts[i].position));u.mem_write(p+24,bytes(contacts[i].direction));u.mem_write(p+36,struct.pack('<f',2));u.mem_write(p+40,struct.pack('<HHhhhH',nodes[i].state,flags,distance,height,nodes[i].distance,nodes[i].height));put(p+56,objectptr if links[i].animation==0 else (objectptr+512 if links[i].has_mesh else 0));put(p+60,0);put(p+64,p+68 if i+1<n else 0)
        put(objectptr+0xe4,animptr);u.mem_write(animptr,bytes([animations[0].state]));u.mem_write(animptr+2,bytes([animations[0].mode]));u.mem_write(animptr+16,struct.pack('<H',animations[0].frame));u.mem_write(animptr+30,struct.pack('<H',resources[0].id))
        u.mem_write(actor+0x18,bytes(a.position));u.mem_write(actor+0x1a0,bytes(a.offset));put(actor+8,a.core);put(actor+0x188,a.flags);u.mem_write(actor+0x180,struct.pack('<H',state.header_flags));u.mem_write(actor+0x19c,struct.pack('<H',1))
        for off,v in zip((0x80,0x8c,0x98),a.facing):u.mem_write(actor+off,struct.pack('<f',v))
        put(actor+0x234,actor+24000);put(actor+24000+0x1c,scene);u.mem_write(scene+20,struct.pack('<H',n));u.mem_write(scene+26,struct.pack('<H',nc));put(scene+88,table if n else 0);put(scene+100,pointptr if nc else 0)
        for i in range(2):u.mem_write(pointptr+i*16,bytes(points[i].position)+struct.pack('<I',pointptr+16 if i==0 else 0))
        put(0x715398,actor if a.player else 0);put(0x7fdd80,0);u.mem_write(0x7fdd84,bytes([controls.transition]));u.mem_write(0x7fdda4,bytes([controls.locked]));u.mem_write(0x7fddd8,bytes(target));put(0x5ce300,camera);put(0x5d2574,0 if state.camera_trigger==absent else table+state.camera_trigger*68)
        put(0x5b684c,0);put(0x4fda64,stop+32)
        entries=(Entry*2)();queue=Queue(entries,0,2);objects=(c.c_uint64*1)(objectptr);bindings=Bindings(c.pointer(queue),actor+24000,objects,1)
        u.mem_write(camera+0x1b0,struct.pack('<f',state.distance));u.mem_write(camera+0x1a8,struct.pack('<f',state.height));u.mem_write(stack,struct.pack('<III',stop,actor,scene))
        u.emu_start(stop+16,stop+18,count=1);u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x4400b0,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
        report=Report();assert not fn(c.byref(s),c.byref(a),c.byref(state),c.byref(controls),target,100,c.byref(report),c.byref(bindings)),case
        head=read(0x5b684c);assert queue.count==bool(head),case
        if head:
            queued_cases+=1
            assert (entries[0].owner,entries[0].object,entries[0].flags)==(read(head),read(head+4),read(head+20)),case
            assert not entries[0].known and read(head+24)==0,case
        assert a.core==read(actor+8) and a.flags==read(actor+0x188),case
        assert bytes(target)==bytes(u.mem_read(0x7fddd8,12)) and controls.locked==u.mem_read(0x7fdda4,1)[0],case
        assert struct.pack('<f',state.distance)==bytes(u.mem_read(camera+0x1b0,4)) and struct.pack('<f',state.height)==bytes(u.mem_read(camera+0x1a8,4)),case
        p=read(0x5d2574);assert state.camera_trigger==((p-table)//68 if p else absent),case
        assert animations[0].state==u.mem_read(animptr,1)[0] and animations[0].mode==u.mem_read(animptr+2,1)[0] and animations[0].frame==struct.unpack('<H',u.mem_read(animptr+16,2))[0],case
        for i in range(n):
            assert (nodes[i].state,nodes[i].flags)==struct.unpack('<HH',u.mem_read(table+i*68+40,4)),(case,i)
            assert (nodes[i].distance,nodes[i].height)==struct.unpack('<hH',u.mem_read(table+i*68+48,4)),(case,i)
    assert queued_cases>0
    return dict(result='PASS',cases=8192,queued_cases=queued_cases,scope='Complete4400b0 calling real43f720 and43f120, diagnostic print and allocator hooks only. Composed native owned arrays: sphere contacts, live animations, camera entry/nearest/restore and skip order. Includes non-spawning flag1 direct/chained activation and absent-message tail. Includes flag4 gates, direct/chained activation and actual427870 queue insertion. Spawn and message payload branches excluded.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
