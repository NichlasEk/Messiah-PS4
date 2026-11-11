"""Compare the unlinked skeletal path against complete original4699e0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_animation import Animation,Track
from check_animation_sequence import Sequence
class State(c.Structure):
    _fields_=[('flags',c.c_uint32),('packed_frame',c.c_uint32),('second_frame',c.c_uint32),('blend',c.c_float),('previous_root',c.c_float*3),('delta',c.c_float*3),('world',c.c_float*12),('actor_height',c.c_float),('frame_height',c.c_float)]
def check(exe,library,pc=None,attached=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);mapped=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(mapped)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,mapped)
    base=0x10000000;u.mem_map(base,0x400000)
    instance=base;dcr=base+1024;nodes=base+0x10000;actor=base+4096;world=base+4352;view=base+4416;delta=base+4480;poses=base+8192;vposes=base+12288;stack=base+0x18000;stop=stack+4096
    parent=base+0x4000
    if attached:world=parent+0x78
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_animation_open.argtypes=[c.POINTER(Animation),c.c_void_p,c.c_size_t]
    lib.messiah_animation_sequence_open.argtypes=[c.POINTER(Sequence),c.POINTER(Animation),c.c_size_t]
    lib.messiah_animation_sequence_track.argtypes=[c.POINTER(Sequence),c.c_uint32,c.POINTER(Track)]
    lib.messiah_animation_sequence_sample.argtypes=[c.POINTER(Sequence),c.c_uint32,c.c_uint32,c.POINTER(c.c_float)]
    lib.messiah_pose_evaluate.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Sequence),c.c_uint16,c.c_float,c.POINTER(Sequence),c.c_uint16,c.c_float,c.POINTER(c.c_float),c.c_size_t,c.POINTER(State),c.POINTER(c.c_float),c.c_size_t,c.POINTER(c.c_float),c.c_size_t]
    corpus=[];realnodes=None;unsupported=0
    if pc:
        idx=(pc/'anim.idx').read_bytes();archive=(pc/'anim.dta').read_bytes()
        model=(pc/'actors/bob/Mod/Test/bob.dcr').read_bytes()
        nodecount=struct.unpack_from('<H',model,28)[0];nodeoff=struct.unpack_from('<I',model,32)[0]
        # scale1 leaves node translations unchanged; remaining node fields are
        # unused by this unlinked, bounds-disabled path.
        realnodes=model[nodeoff:nodeoff+nodecount*140]
        for off in range(0,len(idx),128):
            name=idx[off:off+120].split(b'\0')[0]
            if not name.startswith(b'PC\\ACTORS\\BOB\\'):continue
            start,length=struct.unpack_from('<II',idx,off+120);data=archive[start:start+length]
            duration,rows=struct.unpack_from('<HH',data)
            if rows<2:unsupported+=1;continue
            assert struct.unpack_from('<H',data,8)[0]==nodecount
            corpus.append(data)
    rng=random.Random(46990);cases=0
    for n in range(len(corpus)*4 if pc else 1024):
        u.mem_write(base,b'\0'*0x17000);count=1+n%8;state=State();state.flags=rng.randrange(4)|0x20;state.flags|=4 if n%3 else 0
        state.packed_frame=((n%5)<<16)|rng.randrange(65536);state.second_frame=n%5;state.blend=rng.random()
        for i in range(3):state.previous_root[i]=rng.uniform(-100,100);state.delta[i]=rng.uniform(-5,5)
        for i in range(12):state.world[i]=rng.uniform(-2,2)
        scale=[0.1,1,3.25,-2][n%4];scale2=[1,0.5,-1][n%3]
        vf=(c.c_float*12)(*[rng.uniform(-2,2) for _ in range(12)])
        nodebytes=bytearray(count*140)
        for i in range(count):struct.pack_into('<3fH',nodebytes,i*140,*[rng.uniform(-10,10) for _ in range(3)],rng.randrange(i) if i else 65535)
        if pc:
            nodebytes=realnodes;count=nodecount
            duration=struct.unpack_from('<H',corpus[n//4])[0]
            state.packed_frame=([0,duration//2,duration-1,duration][n%4]<<16)|0x8000
            state.second_frame=duration//2
        nb=c.create_string_buffer(bytes(nodebytes));u.mem_write(nodes,bytes(nodebytes));u.mem_write(dcr+32,struct.pack('<I',nodes))
        seqs=[];parts=[];bufs=[];addresses=[];aflags=[0x80 if n%7==0 else 0,0x80 if n%5==0 else 0]
        for stream in range(2):
            rows=3;duration=2+(n+stream)%2;data=bytearray(12+rows*12+rows*count*8)
            struct.pack_into('<HHIHH',data,0,duration,rows,0,count,0)
            for row in range(rows):
                off=12+rows*12+row*count*8
                struct.pack_into('<H3hI',data,12+row*12,row,*[rng.randrange(-30000,30000) for _ in range(3)],off)
                for j in range(count):struct.pack_into('<4h',data,off+j*8,*[rng.randrange(-16384,16385) for _ in range(4)])
            if pc:
                data=corpus[(n//4+stream)%len(corpus)]
                duration,rows=struct.unpack_from('<HH',data)
            buf=c.create_string_buffer(bytes(data));part=Animation();seq=Sequence()
            assert not lib.messiah_animation_open(c.byref(part),buf,len(data));assert not lib.messiah_animation_sequence_open(c.byref(seq),c.byref(part),1)
            bufs.append(buf);parts.append(part);seqs.append(seq)
            addr=base+0x100000+stream*0x100000;addresses.append(addr)
            u.mem_write(addr,struct.pack('<HHIHH',duration,rows,0,count,aflags[stream]))
            for row in range(rows):
                track=Track();assert not lib.messiah_animation_sequence_track(c.byref(seq),row,c.byref(track))
                qp=addr+12+rows*20+row*count*16;u.mem_write(addr+12+row*20,struct.pack('<I3fI',track.id,*track.values,qp))
                for j in range(count):
                    q=(c.c_float*4)();assert not lib.messiah_animation_sequence_sample(c.byref(seq),row,j,q);u.mem_write(qp+j*16,bytes(q))
        second=bool(rng.randrange(2))
        def w(off,fmt,*values):u.mem_write(instance+off,struct.pack(fmt,*values))
        w(0,'<I',state.flags);w(8,'<4I',dcr,addresses[0],addresses[1] if second else 0,actor)
        w(0x1c,'<3f',*state.previous_root);w(0x34,'<IIf',state.packed_frame,state.second_frame,state.blend);w(0x4c,'<2I',world,view);w(0x5c,'<2I',poses,vposes)
        u.mem_write(world,bytes(state.world));u.mem_write(view,bytes(vf));u.mem_write(delta,bytes(state.delta))
        if attached:
            # Establish the real pointer with4479b0 and real list removal,
            # then execute the model evaluator without actor clock/transform
            # selection overwriting it. All routines run without hooks.
            u.mem_write(actor+16,struct.pack('<I',instance))
            u.mem_write(actor+0x18d,bytes([8 if n%2 else 0]))
            u.mem_write(0x5d25b0,struct.pack('<II',0 if n%2 else actor,actor if n%2 else 0))
            u.mem_write(0x715398,struct.pack('<I',0))
            u.mem_write(instance+0x4c,struct.pack('<I',actor+0x78))
            u.mem_write(stack,struct.pack('<IIIi',stop,parent,actor,-1))
            u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x4479b0,stop,count=1000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            assert struct.unpack('<I',u.mem_read(instance+0x4c,4))[0]==world
        u.mem_write(stack,struct.pack('<IIIff',stop,instance,delta,scale,scale2));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4699e0,stop,count=100000);assert u.reg_read(UC_X86_REG_EIP)==stop
        po=(c.c_float*(count*12))();vp=(c.c_float*(count*12))()
        assert not lib.messiah_pose_evaluate(nb,len(nodebytes),count,c.byref(seqs[0]),aflags[0],scale,c.byref(seqs[1]) if second else None,aflags[1],scale2,vf,100000,c.byref(state),po,len(po),vp,len(vp))
        comparisons=[('poses',bytes(po),poses),('world',bytes(state.world),world),('delta',bytes(state.delta),delta),('root',bytes(state.previous_root),instance+0x1c),('height',struct.pack('<f',state.actor_height),actor+0x58),('frameheight',struct.pack('<f',state.frame_height),instance+0x40),('flags',struct.pack('<I',state.flags),instance),('frames',struct.pack('<II',state.packed_frame,state.second_frame),instance+0x34)]
        if state.flags&4:comparisons.append(('view',bytes(vp),vposes))
        for name,expected,addr in comparisons:
            actual=bytes(u.mem_read(addr,len(expected)));assert expected==actual,(n,name,expected.hex(),actual.hex())
        cases+=1
    return dict(result='PASS',cases=cases,real_assets=len(corpus),single_row_unsupported=unsupported,attached=attached,scope=('Original4479b0 attachment followed by complete4699e0; parent matrix pointer and writeback. ' if attached else '')+'Complete original4699e0, no hooks; unlinked bones, single/blended streams, view poses, root delta and flags. Bounds, bone overrides and full actor/frame scheduling excluded.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);p.add_argument('--bob-pc',type=Path);p.add_argument('--attached',action='store_true');a=p.parse_args();print(json.dumps(check(a.exe,a.library,a.bob_pc,a.attached),indent=2))
