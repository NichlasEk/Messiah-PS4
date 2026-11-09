"""Compare original movement loop using scripted query outcomes on both sides."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_collision_face import Sweep,Face
from check_collision_response import Motion
from check_collision_polygon_contact import Association

class Move(c.Structure):
    _fields_=[('sweep',Sweep),('face',Face),('association',Association),('position',c.c_float*3),
              ('flags',c.c_uint32),('material_flags',c.c_uint32),('queries',c.c_uint32),('contacts',c.c_uint32)]
Callback=c.CFUNCTYPE(c.c_int,c.c_void_p,c.POINTER(c.c_float),c.c_float,c.POINTER(Sweep),c.POINTER(Face),c.POINTER(Association),c.POINTER(c.c_uint32))


def compare(executable,library,auxiliary=False,point=False,prepared=False,ray_wrapper=False):
    if ray_wrapper:
        if auxiliary or prepared:raise ValueError("Ray wrapper test requires plain motion")
        point=True
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;owner=base+4096;material=base+8192;obj=base+12288;stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.mem_write(base+60000,b'\xdb\xe3')
    script=[];original_queries=[];native_queries=[]
    def outcome(index):return script[index] if index<len(script) else None
    def hook(uc,address,size,user):
        esp=uc.reg_read(UC_X86_REG_ESP);q=struct.unpack('<I',uc.mem_read(esp+4,4))[0]
        original_queries.append(bytes(uc.mem_read(q+0x14,40))+bytes(uc.mem_read(q+0x4c,16)))
        contact=outcome(len(original_queries)-1)
        if contact:
            fraction,normal,props,special=contact
            uc.mem_write(q+4,struct.pack('<f',fraction));uc.mem_write(q+0x64,struct.pack('<3f',*normal))
            uc.mem_write(q+0x5c,struct.pack('<I',material));uc.mem_write(q+0x94,struct.pack('<II',obj,owner))
            uc.mem_write(material+40,struct.pack('<H',props));uc.mem_write(obj+228,struct.pack('<I',special))
        ret=struct.unpack('<I',uc.mem_read(esp,4))[0];uc.reg_write(UC_X86_REG_ESP,esp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    uc.hook_add(UC_HOOK_CODE,hook,begin=0x429760,end=0x429760)
    @Callback
    def callback(context,center,radius,sweep,face,association,mask):
        s=sweep.contents
        native_queries.append(bytes(s.start)+bytes(s.end)+bytes(s.direction)+struct.pack('<f',s.scale)+struct.pack('<4f',*center[:3],radius))
        contact=outcome(len(native_queries)-1)
        if not contact:return 0
        fraction,normal,props,special=contact
        s.upper=fraction
        for i in range(3):s.normal[i]=normal[i]
        association.contents.material=material;association.contents.object=obj;association.contents.owner=owner
        mask[0]=0x30000|props|(0x400 if special else 0)
        return 1
    fn=getattr(c.CDLL(str(library.resolve())), "messiah_collision_move_prepared" if prepared else "messiah_collision_move_motion" if auxiliary else "messiah_collision_move")
    fn.argtypes=[c.POINTER(Move),c.c_uint,Callback,c.c_void_p]+([c.POINTER(Motion)] if auxiliary or prepared else [])+([c.c_void_p] if prepared else [])
    rng=random.Random(0x42a270);vector=c.c_float*3;total_queries=0;zero=0
    for case in range(1000):
        start=vector(*(rng.uniform(-100,100) for _ in range(3)))
        end=vector(*(start[i]+(rng.uniform(-20,20) if case%20 else 0) for i in range(3)))
        limit=1+case%4;script.clear();original_queries.clear();native_queries.clear()
        for i in range(case%5):
            n=vector(*(rng.uniform(-1,1) for _ in range(3)))
            script.append((c.c_float(rng.uniform(0,.95)).value,n,1<<(i%8),i%2))
        prior_fraction=c.c_float(rng.random()).value
        prior_normal=vector(*(rng.uniform(-10,10) for _ in range(3)))
        prior_marker=rng.randrange(2**32)
        state=Move();state.sweep=Sweep(start,end,vector(),0 if point else .5,0,0,prior_fraction,prior_marker,prior_normal);state.flags=5
        uc.emu_start(base+60000,base+60002,count=1)
        uc.mem_write(0x5b1930,bytes(256));uc.mem_write(0x5b1934,struct.pack('<f',prior_fraction));uc.mem_write(0x5b193c,struct.pack('<I',prior_marker));uc.mem_write(0x5b1994,bytes(prior_normal))
        uc.mem_write(0x5b684c,bytes(4));uc.mem_write(0x5b19c0,bytes(4))
        uc.mem_write(owner,bytes(64));uc.mem_write(owner+2,struct.pack('<H',3));uc.mem_write(owner+0x16,b'\1\1')
        uc.mem_write(owner+0x1c,struct.pack('<I',base+16384));uc.mem_write(base+512,bytes(start));uc.mem_write(base+528,bytes(end));uc.mem_write(base+768,struct.pack('<I',5))
        motion=Motion(vector(3,4,5),0 if case%3==0 else -1 if case%3==1 else rng.uniform(.001,4),(c.c_double*3)(7,8,9))
        uc.mem_write(base+800,bytes(motion)[:16])
        initial=(c.c_float*4)(*(rng.uniform(-1,1) for _ in range(3)),0 if case%17==0 else rng.uniform(.1,30))
        uc.mem_write(base+832,bytes(initial))
        radius_bits=struct.unpack('<I',struct.pack('<f',state.sweep.radius))[0]
        uc.mem_write(stack,struct.pack('<14I',stop,base+256,owner,base+512,base+528,radius_bits,base+832 if prepared else 0,limit,base+800 if auxiliary else 0,0 if point else 1,base+768,0,0,0))
        if ray_wrapper:
            uc.mem_write(stack,struct.pack('<12I',stop,base+256,owner,base+512,base+528,0,limit,0,base+768,0,0,0))
        uc.reg_write(UC_X86_REG_ESP,stack);uc.emu_start(0x42b0d0 if ray_wrapper else 0x42a270,stop,timeout=1_000_000,count=50000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        status=fn(c.byref(state),limit,callback,None,*([c.byref(motion) if auxiliary else None] if auxiliary or prepared else []),*([c.cast(initial,c.c_void_p)] if prepared else []))
        if auxiliary and bytes(motion)[:16]!=bytes(uc.mem_read(base+800,16)):
            raise ValueError(f'Auxiliary mismatch {case}: {list(motion.direction)}, {motion.scale}; {struct.unpack("<4f",uc.mem_read(base+800,16))}')
        if status:raise ValueError(f'Native failed {case}/{status}')
        if original_queries!=native_queries:raise ValueError(f'Query sequence mismatch {case}: {len(original_queries)}/{len(native_queries)}')
        if bytes(state.position)!=bytes(uc.mem_read(base+256,12)):raise ValueError(f'Position mismatch {case}: {list(state.position)}/{struct.unpack("<3f",uc.mem_read(base+256,12))}')
        if state.flags!=struct.unpack('<I',uc.mem_read(base+768,4))[0] or state.material_flags!=struct.unpack('<I',uc.mem_read(0x5b1990,4))[0]:raise ValueError(f'Flags mismatch {case}')
        if state.queries!=len(original_queries) or state.contacts!=struct.unpack('<I',uc.mem_read(0x5b19a0,4))[0]:raise ValueError('Counter mismatch')
        assert struct.pack('<f',state.sweep.upper)==bytes(uc.mem_read(0x5b1934,4)),(case,'fraction carry')
        assert bytes(state.sweep.normal)==bytes(uc.mem_read(0x5b1994,12)),(case,'normal carry')
        assert state.sweep.response_marker==struct.unpack('<I',uc.mem_read(0x5b193c,4))[0],(case,'marker carry')
        total_queries+=state.queries;zero+=state.queries==0
    return dict(result='PASS',cases=1000,queries=total_queries,zero_motion_cases=zero,
        auxiliary=auxiliary,point=point,prepared=prepared,ray_wrapper=ray_wrapper,scope=('Original42b0d0 wrapper plus ' if ray_wrapper else '')+'Entire original 0x42a270 control/response with scene query calls replaced by identical scripted contact outcomes; no cache or dynamic preprocessing; optional auxiliary record compared. Not end-to-end original scene collision.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    p.add_argument('--auxiliary',action='store_true');p.add_argument('--point',action='store_true');p.add_argument('--prepared',action='store_true')
    p.add_argument('--ray-wrapper',action='store_true')
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library,a.auxiliary,a.point,a.prepared,a.ray_wrapper),indent=2))
