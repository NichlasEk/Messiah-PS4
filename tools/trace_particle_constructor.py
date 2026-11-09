"""Execute original43af10 with actual CMP template/header and explicit cached image metadata.
Only host allocation and the visibility service are substituted; not gameplay proof.
"""
import argparse,hashlib,json,struct,random,ctypes as c
from pathlib import Path

def trace(root,exe,seed=(1,2,3),visible=1,library=None,scene_flags=(1,1),existing=False,geometric_visibility=False):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UcError
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_ESI
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x200000)
    header_addr=base;cached=base+4096;actor=base+8192;scene=base+12288;matrix=base+16384;vectors=base+20480
    heap=base+0x10000;stack=base+0x180000;stop=base+0x190000;allocator=stop+16
    cmp=(root/'Messiah.cmp').read_bytes();h=struct.unpack_from('<11I',cmp)
    table_start=44+h[0]*264;template=cmp[table_start+41*516:table_start+42*516];header_id=struct.unpack_from('<H',template,0xd0)[0]
    at=table_start+h[1]*516+h[2]*103
    for i in range(h[3]):
        size=542+struct.unpack_from('<I',cmp,at)[0]
        if struct.unpack_from('<H',cmp,at+4)[0]==header_id:break
        at+=size
    else:raise AssertionError('missing image header')
    header=bytearray(cmp[at:at+542]);struct.pack_into('<I',header,0x11c,cached);struct.pack_into('<I',header,0x21a,0)
    u.mem_write(header_addr,bytes(header));u.mem_write(0x5d25ac,struct.pack('<I',header_addr))
    path=cmp[at+542:at+size].split(b'\0')[0].decode().replace('\\','/')
    image_file=next(p for p in root.rglob('*') if str(p.relative_to(root)).lower()==path.lower())
    frames,width,height=struct.unpack_from('<3I',image_file.read_bytes())
    u.mem_write(cached,struct.pack('<3I',frames,width,height))
    previous=base+0x8000 if existing else 0
    sentinel=bytes([0x6b])*516
    if previous:u.mem_write(previous,sentinel)
    u.mem_write(0x5c1e30+41*516,template);u.mem_write(0x5c1e2c,struct.pack('<I',previous))
    u.mem_write(0x5c1e20,bytes(4))
    u.mem_write(actor+0x10,struct.pack('<I',base+24576));u.mem_write(base+24576+0x4c,struct.pack('<I',matrix))
    u.mem_write(actor+0x234,struct.pack('<I',scene));u.mem_write(scene+22,bytes(scene_flags))
    u.mem_write(matrix,struct.pack('<12f',1,0,0,0,1,0,0,0,1,0,0,0))
    u.mem_write(vectors,struct.pack('<6f',1,2,3,0,1,0))
    camera_planes=[0,0,0,1000000]*5
    if not visible:camera_planes[3]=-1000000
    if geometric_visibility:
        camera=base+0xa000;u.mem_write(camera+0xe0,struct.pack('<20f',*camera_planes))
        u.mem_write(0x4fda50,struct.pack('<I',camera));u.mem_write(0x71531c,struct.pack('<I',scene))
    u.mem_write(0x4f70dc,struct.pack('<3I',*seed));u.mem_write(0x4fdb50,bytes(4))
    u.mem_write(0x4fda64,struct.pack('<I',allocator))
    allocations=[];visibility=[];calls={};visited=set();steps=0;tail=[];spread=[];spread_after=[];vector_inputs=[];identity_inputs=[];script_inputs=[]
    def hook(uc,address,size,unused):
        nonlocal heap,steps
        steps+=1;visited.add(address)
        if address==0x43b0c5:
            script_inputs.append(bytes(uc.mem_read(0x5c1e30+41*516,516)))
        if address==0x43b136:
            identity_inputs.append(bytes(uc.mem_read(uc.reg_read(UC_X86_REG_ESI),516)))
        if address==0x43b242:
            vector_inputs.append(bytes(uc.mem_read(uc.reg_read(UC_X86_REG_EBP),516)))
        if address==0x439db0:
            sp=uc.reg_read(UC_X86_REG_ESP);pointer=struct.unpack('<I',uc.mem_read(sp+4,4))[0]
            assert struct.unpack('<I',uc.mem_read(0x5c1e2c,4))[0]==pointer
            assert struct.unpack('<I',uc.mem_read(pointer+0x200,4))[0]==previous
            spread.append((pointer,bytes(uc.mem_read(pointer,516)),bytes(uc.mem_read(0x4f70dc,12))))
        if address==0x43b31f:
            spread_after.append((bytes(uc.mem_read(spread[-1][0],516)),bytes(uc.mem_read(0x4f70dc,12))))
        if address==0x43b8ed:
            tail.append((bytes(uc.mem_read(uc.reg_read(UC_X86_REG_EBP),516)),bytes(uc.mem_read(0x4f70dc,12))))
        if address in [0x439d30,0x439db0,0x467020,0x467080,0x440610]:calls[hex(address)]=calls.get(hex(address),0)+1
        if address not in [allocator,0x43ef60]:return
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        if address==allocator:
            count=struct.unpack('<I',uc.mem_read(sp+4,4))[0];assert 0<count<0x10000
            allocations.append(dict(address=heap,size=count));uc.mem_write(heap,bytes([0xa5])*count)
            uc.reg_write(UC_X86_REG_EAX,heap);heap+=(count+15)&~15
        else:
            visibility.append(list(struct.unpack('<4I',uc.mem_read(sp+4,16))))
            if geometric_visibility:return # Execute real43ef60 with supplied camera planes.
            uc.reg_write(UC_X86_REG_EAX,visible) # Explicit service result, not inferred visibility.
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook)
    u.mem_write(stack,struct.pack('<10I',stop,41,vectors,vectors+12,matrix,actor,0xffffffff,0,0,0))
    u.reg_write(UC_X86_REG_ESP,stack);error=None
    try:u.emu_start(0x43af10,stop,count=100000)
    except UcError as e:error=str(e)
    pc=u.reg_read(UC_X86_REG_EIP);result=u.reg_read(UC_X86_REG_EAX)
    report=dict(completed=pc==stop,error=error,pc=hex(pc),result=hex(result),instructions=steps,template=41,header=header_id,seed=list(seed),visible=visible,image_frames=frames,image_width=width,image_height=height,allocations=allocations,visibility_calls=visibility,calls=calls,rng=list(struct.unpack('<3I',u.mem_read(0x4f70dc,12))),scope='Original43af10 with real template41/header26, explicit cached image dimensions and identity matrix; allocator and explicit visibility result substituted. No actual scene visibility/GPU/native particle proof.')
    report['list_head']=struct.unpack('<I',u.mem_read(0x5c1e2c,4))[0]
    report['previous_head']=previous
    report['rejected_count']=struct.unpack('<I',u.mem_read(0x5c1e20,4))[0]
    report['template_header']=struct.unpack('<I',u.mem_read(0x5c1e30+41*516+0x1f4,4))[0]
    if previous:assert bytes(u.mem_read(previous,516))==sentinel
    if pc==stop:
        assert report['list_head']==(result or previous)
        if result:assert struct.unpack('<I',u.mem_read(result+0x200,4))[0]==previous
    if pc==stop and result and allocations:
        output=bytes(u.mem_read(result,516));report['changed_words']=[dict(offset=hex(i),before=template[i:i+4].hex(),after=output[i:i+4].hex()) for i in range(0,516,4) if template[i:i+4]!=output[i:i+4]]
        report['instance_sha256']=hashlib.sha256(output).hexdigest()
        report['phase']=struct.unpack_from('<f',output,0xec)[0]
        report['position']=list(struct.unpack_from('<3f',output,0x54))
        report['direction']=list(struct.unpack_from('<3f',output,0x78))
        if library:
            assert len(tail)==1
            class Random(c.Structure):_fields_=[('words',c.c_uint32*3)]
            state=Random.from_buffer_copy(tail[0][1]);record=c.create_string_buffer(tail[0][0])
            lib=c.CDLL(str(library.resolve()))
            size_fn=lib.messiah_particle_init_size
            size_fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Random)]
            assert not size_fn(record,516,c.byref(state))
            fn=lib.messiah_particle_init_tail
            fn.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(Random)]
            assert not fn(record,516,frames,c.byref(state))
            assert record.raw[:516]==output and bytes(state)==bytes(u.mem_read(0x4f70dc,12))
            report['native_size_tail_match']=True
            assert len(spread)==len(spread_after)==1
            state=Random.from_buffer_copy(spread[0][2]);record=c.create_string_buffer(spread[0][1])
            spread_fn=lib.messiah_particle_init_spread
            spread_fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Random)]
            assert not spread_fn(record,516,c.byref(state))
            assert record.raw[:516]==spread_after[0][0] and bytes(state)==spread_after[0][1]
            report['native_spread_match']=True
            state=Random.from_buffer_copy(spread[0][2]);record=c.create_string_buffer(spread[0][1])
            numeric=lib.messiah_particle_init_numeric
            numeric.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(Random)]
            assert not numeric(record,516,frames,c.byref(state))
            assert record.raw[:516]==output and bytes(state)==bytes(u.mem_read(0x4f70dc,12))
            report['native_numeric_match']=True
            assert len(vector_inputs)==1
            assert len(identity_inputs)==1
            class Identity(c.Structure):_fields_=[('scene',c.c_uint32),('owner',c.c_uint32),('transform',c.c_uint32),('previous',c.c_uint32),('script_variables',c.c_uint32),('override_value',c.c_int32),('group',c.c_uint16),('mode',c.c_uint8)]
            identity=Identity(scene,actor,matrix,previous,0,-1,0,0)
            assert len(script_inputs)==1
            class ImageBinding(c.Structure):_fields_=[('header',c.c_uint32),('image',c.c_uint32),('flags',c.c_uint16),('radius',c.c_uint16)]
            image_binding=ImageBinding(header_addr,cached,struct.unpack_from('<H',header,6)[0],struct.unpack_from('<H',header,0x20)[0])
            vector_record=c.create_string_buffer(template)
            lib.messiah_particle_template_image.argtypes=[c.c_void_p,c.c_size_t,c.c_uint32,c.POINTER(ImageBinding)]
            assert not lib.messiah_particle_template_image(vector_record,516,0,c.byref(image_binding))
            assert vector_record.raw[:516]==script_inputs[0]
            report['native_template_image_match']=True
            lib.messiah_particle_template_script.argtypes=[c.c_void_p,c.c_size_t,c.c_int32,c.c_void_p]
            assert not lib.messiah_particle_template_script(vector_record,516,-1,None)
            assert vector_record.raw[:516]==identity_inputs[0]
            report['native_template_script_match']=True
            lib.messiah_particle_init_identity.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Identity)]
            assert not lib.messiah_particle_init_identity(vector_record,516,c.byref(identity))
            assert vector_record.raw[:516]==vector_inputs[0]
            report['native_identity_match']=True
            native_vectors=(c.c_float*6)(1,2,3,0,1,0)
            native_matrix=(c.c_float*12)(1,0,0,0,1,0,0,0,1,0,0,0)
            lib.messiah_particle_init_vectors.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_void_p,c.c_void_p]
            assert not lib.messiah_particle_init_vectors(vector_record,516,native_vectors,c.byref(native_vectors,12),native_matrix)
            assert vector_record.raw[:516]==spread[0][1]
            report['native_vectors_match']=True
            # Integrate the owned native list with real decoded image data.
            palette_file=next(p for p in root.rglob('*') if str(p.relative_to(root)).lower()=='pc/fx/palette/explo.pal')
            image_bytes=image_file.read_bytes();palette_bytes=palette_file.read_bytes()
            image_buf=c.create_string_buffer(image_bytes);palette_buf=c.create_string_buffer(palette_bytes)
            owned=c.c_void_p();particles=c.c_void_p();particle=c.c_void_p()
            lib.messiah_pik_image_create.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(c.c_void_p)]
            lib.messiah_pik_image_release.argtypes=[c.c_void_p]
            lib.messiah_particle_list_create.argtypes=[c.c_size_t,c.POINTER(c.c_void_p)]
            lib.messiah_particle_list_destroy.argtypes=[c.c_void_p]
            lib.messiah_particle_list_insert.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.c_void_p,c.POINTER(Random),c.POINTER(c.c_void_p)]
            lib.messiah_particle_record.argtypes=[c.c_void_p];lib.messiah_particle_record.restype=c.c_void_p
            try:
                assert not lib.messiah_pik_image_create(image_buf,len(image_bytes),palette_buf,len(palette_bytes),16*1024*1024,c.byref(owned))
                # Compare the single native spawn entry, starting from pristine CMP template.
                class Spawn(c.Structure):_fields_=[('template_index',c.c_size_t),('identity',Identity),('position',c.c_float*3),('direction',c.c_float*3),('matrix',c.POINTER(c.c_float)),('value4f7124',c.c_float),('value5bce18',c.c_float)]
                class Scene(c.Structure):_fields_=[('token',c.c_uint32),('present',c.c_uint8),('enabled',c.c_uint8),('loaded',c.c_uint8),('transform_visibility',c.c_uint8),('matrix',c.c_float*12)]
                ImageCall=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.c_void_p,c.POINTER(c.c_uint32),c.POINTER(ImageBinding),c.POINTER(c.c_void_p))
                SceneCall=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_uint32,c.c_uint16,c.POINTER(Scene))
                VisibleCall=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_uint32,c.POINTER(c.c_float),c.c_float,c.POINTER(c.c_int8))
                events=[]
                @ImageCall
                def image_service(context,index,record,cached_out,binding_out,image_out):
                    events.append('image')
                    if index!=41:return -1
                    cached_out[0]=0;binding_out[0]=image_binding;image_out[0]=owned.value;return 0
                @SceneCall
                def scene_service(context,owner,group,scene_out):
                    events.append('scene')
                    if owner!=actor or group!=0:return -1
                    scene_out[0]=Scene(scene,1,1,1,1,native_matrix);return 0
                @VisibleCall
                def visible_service(context,token,point,radius,visible_out):
                    events.append('visible')
                    if token!=scene or list(point[:3])!=[1,2,3] or radius!=image_binding.radius:return -1
                    if geometric_visibility:
                        planes=(c.c_float*20)(*camera_planes)
                        lib.messiah_particle_visibility.argtypes=[c.c_void_p,c.c_float,c.c_void_p,c.c_void_p,c.POINTER(c.c_int8)]
                        return lib.messiah_particle_visibility(point,radius,planes,None,visible_out)
                    visible_out[0]=1;return 0
                class Services(c.Structure):_fields_=[('context',c.c_void_p),('image',ImageCall),('scene',SceneCall),('visible',VisibleCall),('script',c.c_void_p)]
                services=Services(None,image_service,scene_service,visible_service,None)
                request=Spawn(41,identity,(c.c_float*3)(1,2,3),(c.c_float*3)(0,1,0),native_matrix,0,0)
                spawn_list=c.c_void_p();spawned=c.c_void_p();rejects=c.c_uint32();spawn_rng=Random((c.c_uint32*3)(*seed))
                spawn_template=c.create_string_buffer(template)
                lib.messiah_particle_spawn.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(Spawn),c.POINTER(Services),c.POINTER(Random),c.POINTER(c.c_uint32),c.POINTER(c.c_void_p)]
                try:
                    assert not lib.messiah_particle_list_create(1,c.byref(spawn_list))
                    assert not lib.messiah_particle_spawn(spawn_list,spawn_template,516,c.byref(request),c.byref(services),c.byref(spawn_rng),c.byref(rejects),c.byref(spawned))
                    assert events==['image','scene','visible'] and rejects.value==0
                    assert c.string_at(lib.messiah_particle_record(spawned),516)==output
                    assert bytes(spawn_rng)==bytes(u.mem_read(0x4f70dc,12))
                    report['native_spawn_match']=True
                finally:lib.messiah_particle_list_destroy(spawn_list)
                assert not lib.messiah_particle_list_create(2,c.byref(particles))
                state=Random.from_buffer_copy(spread[0][2]);record=vector_record
                assert not lib.messiah_particle_list_insert(particles,record,516,owned,c.byref(state),c.byref(particle))
                lib.messiah_pik_image_release(owned);owned=c.c_void_p()
                c.memset(record,0,516);c.memset(image_buf,0,len(image_bytes));c.memset(palette_buf,0,len(palette_bytes))
                assert c.string_at(lib.messiah_particle_record(particle),516)==output
                assert bytes(state)==bytes(u.mem_read(0x4f70dc,12))
                report['native_owned_numeric_match']=True
            finally:
                lib.messiah_particle_list_destroy(particles)
                lib.messiah_pik_image_release(owned)

    return report
def audit(root,exe,library=None):
    rng=random.Random(43);phases=[]
    for i in range(16):
        seed=[rng.getrandbits(32) for _ in range(3)]
        for visible in [0,1]:
            r=trace(root,exe,seed,visible,library,existing=bool(i%2))
            assert r['completed'] and not r['error'] and len(r['visibility_calls'])==1
            if visible:
                assert len(r['allocations'])==1 and r['allocations'][0]['size']==516
                assert r['result']==hex(r['allocations'][0]['address'])
                assert r['calls']['0x439d30']==1
                assert r['position']==[1,2,3] and r['direction']==[0,1,0]
                phases.append(r['phase'])
            else:
                assert not r['allocations'] and r['result']=='0x0' and r['rng']==seed
            assert r['rejected_count']==(not visible)
            assert r['template_header'] # Resource binding occurs even on visibility rejection.
    for flags in [(0,0),(0,1),(1,0)]:
        for existing in [False,True]:
            r=trace(root,exe,(1,2,3),1,library,flags,existing)
            assert r['completed'] and not r['error'] and r['result']=='0x0'
            assert not r['allocations'] and not r['visibility_calls']
            assert r['rng']==[1,2,3] and r['rejected_count']==1 and r['template_header']
    for i in range(4):
        seed=[rng.getrandbits(32) for _ in range(3)]
        for visible in [0,1]:
            r=trace(root,exe,seed,visible,library,geometric_visibility=True)
            assert r['completed'] and not r['error'] and len(r['visibility_calls'])==1
            assert bool(r['allocations'])==bool(visible)
            if not visible:assert r['result']=='0x0' and r['rng']==seed
    return dict(result='PASS',geometric_visibility_cases=8,scene_gate_cases=6,list_publication_checked=True,cases=32,created=16,visibility_rejected=16,
        native_numeric_compared=bool(library),native_owned_numeric_compared=bool(library),native_vectors_compared=bool(library),native_identity_compared=bool(library),native_template_script_compared=bool(library),native_template_image_compared=bool(library),native_spawn_compared=bool(library),native_spawn_cases=20 if library else 0,phase_min=min(phases),phase_max=max(phases),
        scope='Original constructor with explicit cached image/identity transform and substituted allocator/visibility. Eight additional cases run actual43ef60 using supplied camera planes. Optional native image-branch spawn compares20 created records and RNG from pristine CMP through owned instance, using controlled scene/image/visibility services. Reject cases exercise original only here; native rejection ordering covered by C tests. No actual scene visibility/world/VM/GPU proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('--rng',nargs=3,type=lambda x:int(x,0),default=[1,2,3]);p.add_argument('--visible',type=int,choices=[0,1],default=1);p.add_argument('--audit',action='store_true');p.add_argument('--library',type=Path);a=p.parse_args();print(json.dumps(audit(a.root,a.exe,a.library) if a.audit else trace(a.root,a.exe,a.rng,a.visible,a.library),indent=2))
