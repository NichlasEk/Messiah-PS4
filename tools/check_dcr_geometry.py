"""Compare immutable DCR geometry spans with original4679b0 on local files."""
import argparse, ctypes as c, hashlib, json, struct
from pathlib import Path
from check_dcr_prepare import View
from check_dcr_material import Part
class Group(c.Structure):
    _fields_=[(n,c.c_size_t) for n in ('part','group','part_offset','group_offset','records_offset','record_count')]+[('part_flags',c.c_uint16),('swapped_count',c.c_uint8)]
class Vertex(c.Structure):
    _fields_=[('position',c.c_float*3),('weight',c.c_float),('node',c.c_int32),('normal',c.c_float*3)]
class Geometry(c.Structure):
    _fields_=[(n,c.c_size_t) for n in ('group_count','record_count','vertex_offset','vertex_count')]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EDX
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    files=sorted(p for p in root.rglob('*') if p.suffix.lower()=='.dcr');assert files
    base=0x10000000;extent=(max(p.stat().st_size for p in files)+4095)&~4095
    u.mem_map(base,extent+0x200000);stack=base+extent+0x10000;stop=stack+0x1000;alloc=stop+16;free=stop+32;heap=stop+4096
    u.mem_write(0x5d31c0,struct.pack('<II',alloc,free))
    def word(at):return struct.unpack('<I',u.mem_read(at,4))[0]
    observed=[];allocations=0
    def hook(uc,address,size,unused):
        nonlocal allocations
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==0x467ac1:
            observed.append((word(sp+0x14)-base,uc.reg_read(UC_X86_REG_EDX)))
            return
        if address==alloc:
            assert word(sp+4)<0x100000
            uc.reg_write(UC_X86_REG_EAX,heap);allocations+=1
        uc.reg_write(UC_X86_REG_EIP,word(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    for address in (0x424660,0x467ac1,alloc,free):u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_dcr_open.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(View)]
    lib.messiah_dcr_geometry.argtypes=[c.POINTER(View),c.c_size_t,c.POINTER(Geometry)]
    lib.messiah_dcr_group.argtypes=[c.POINTER(View),c.c_size_t,c.c_size_t,c.c_size_t,c.POINTER(Group)]
    lib.messiah_dcr_geometry_prepare.argtypes=[c.POINTER(View),c.c_size_t,c.c_void_p,c.c_size_t]
    lib.messiah_dcr_vertices.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_size_t,c.c_float,c.POINTER(Vertex),c.c_size_t]
    lib.messiah_dcr_uv_prepare.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Part),c.c_size_t,c.c_uint,c.c_size_t,c.c_void_p,c.c_size_t]
    groups=records=vertices=expansions=uv_cases=0
    for path in files:
        data=path.read_bytes();buf=c.create_string_buffer(data);view=View();geometry=Geometry()
        assert not lib.messiah_dcr_open(buf,len(data),c.byref(view)),path
        assert not lib.messiah_dcr_geometry(c.byref(view),1000000,c.byref(geometry)),path
        expected=[];descriptors=[]
        for i in range(data[0]):
            part=struct.unpack_from('<I',data,40+i*4)[0]
            for j in range(data[part]):
                group=Group();assert not lib.messiah_dcr_group(c.byref(view),i,j,256,c.byref(group)),(path,i,j)
                expected.append((group.records_offset,group.record_count));descriptors.append(group)
        observed.clear();u.mem_write(base,data);u.mem_write(stack,struct.pack('<II',stop,base));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4679b0,stop,count=20000000)
        assert u.reg_read(UC_X86_REG_EIP)==stop,path
        assert expected==observed,(path,'streams')
        for group in descriptors:
            assert word(base+40+group.part*4)==base+group.part_offset,path
            assert word(base+group.part_offset+36+group.group*4)==base+group.group_offset,path
            assert word(base+group.group_offset+4)==base+group.records_offset,path
        assert geometry.group_count==len(observed) and geometry.record_count==sum(n for _,n in observed),path
        assert geometry.vertex_count==(u.reg_read(UC_X86_REG_EAX)+1 if view.node_count else 0),(path,'vertices')
        assert word(base+36)==base+geometry.vertex_offset,path
        prepared=c.create_string_buffer(len(data))
        assert not lib.messiah_dcr_geometry_prepare(c.byref(view),1000000,prepared,len(data)),path
        relocated=bytes(u.mem_read(base,len(data)));original=bytearray(relocated);relocations=[]
        def unbase(at):
            relocations.append(at)
            value=struct.unpack_from('<I',original,at)[0]
            assert value>=base,(path,at,value)
            struct.pack_into('<I',original,at,value-base)
        unbase(36)
        for i in range(data[0]):
            part=struct.unpack_from('<I',data,40+i*4)[0]
            unbase(40+i*4)
            if struct.unpack_from('<H',data,part+2)[0]:unbase(part+24)
            shared=struct.unpack_from('<I',original,part+28)[0]
            if shared:
                unbase(part+28);unbase(shared-base+4)
            for j in range(data[part]):
                sub=struct.unpack_from('<I',data,part+36+j*4)[0]
                unbase(part+36+j*4);unbase(sub+4)
        assert prepared.raw==original,(path,'transformed bytes',next((i for i,(a,b) in enumerate(zip(prepared.raw,original)) if a!=b),None))
        variants=[]
        for flags in (0,0x400):
            parts=(Part*data[0])()
            for i in range(data[0]):parts[i]=Part(1+i*3,2+i*5,83+i*7,126+i*9,0,512,212+i*13)
            variants.append((flags,parts))
        for cache in path.parent.iterdir():
            if cache.stem.lower()==path.stem.lower() and cache.suffix.lower() in ('.000max','.000min'):
                payload=cache.read_bytes();variants.append((0,(Part*data[0]).from_buffer_copy(payload[2:2+14*data[0]])))
        for flags,parts in variants:
            options=stop+256;u.mem_write(base,relocated)
            u.mem_write(options,struct.pack('<H',flags)+b'\0'*12+bytes(parts))
            u.mem_write(stack,struct.pack('<3I',stop,base,options));u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x468320,stop,count=20000000);assert u.reg_read(UC_X86_REG_EIP)==stop,(path,'UV return')
            original_uv=bytearray(u.mem_read(base,len(data)))
            for at in relocations:
                struct.pack_into('<I',original_uv,at,struct.unpack_from('<I',original_uv,at)[0]-base)
            output=c.create_string_buffer(len(data))
            assert not lib.messiah_dcr_uv_prepare(prepared,len(data),parts,len(parts),flags,1000000,output,len(data)),(path,'nativeUV')
            assert output.raw==original_uv,(path,'UV bytes',flags,next((i for i,(a,b) in enumerate(zip(output.raw,original_uv)) if a!=b),None))
            uv_cases+=1
        u.mem_write(base,relocated)
        if view.node_count:
            options=stop+256
            for scale in (0,0.01,0.5,1,2,-1):
                scale=c.c_float(scale).value
                u.mem_write(base+36,struct.pack('<I',base+geometry.vertex_offset))
                u.mem_write(options+0xee,struct.pack('<f',scale))
                u.mem_write(stack,struct.pack('<4I',stop,base,options,geometry.vertex_count-1))
                u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x467da0,stop,count=2000000)
                assert u.reg_read(UC_X86_REG_EIP)==stop,path
                expanded=(Vertex*geometry.vertex_count)()
                assert not lib.messiah_dcr_vertices(prepared,len(data),geometry.vertex_offset,geometry.vertex_count,scale,expanded,len(expanded)),(path,scale)
                assert bytes(expanded)==bytes(u.mem_read(word(base+36),len(bytes(expanded)))),(path,scale,'expanded vertices')
                expansions+=1
        assert buf.raw[:len(data)]==data
        groups+=geometry.group_count;records+=geometry.record_count;vertices+=geometry.vertex_count
    return dict(result='PASS',files=len(files),groups=groups,records=records,vertices=vertices,allocation_calls=allocations,vertex_expansions=expansions,uv_cases=uv_cases,scope='Full original4679b0; only logging/allocation/free services replaced. Stream offsets/counts captured before vertex processing; maximum index and vertex relocation compared. Native input immutable. Owned prepared bytes match entire original file after normalizing relocated pointers to offsets, including shared-table rotations, flags and vertex mutations. Optional467da0 expanded32B vertices compared at six scales. Full468320 UV stage compared without hooks using synthetic rectangles/flags and real cached rectangles.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('root','exe','library'):p.add_argument(name,type=Path)
    a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
