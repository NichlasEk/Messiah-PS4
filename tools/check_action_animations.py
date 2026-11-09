"""Compare action animation grouping with original 440a70 and 440700.
Resource provider supplies independently expanded local archive data; allocator,
free and sound lookup are replaced. No playback/sound execution is claimed.
"""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from check_animation import Animation, Archive
from check_animation_sequence import Sequence
from check_action_lists import Action

class Group(c.Structure):
    _fields_=[('sequence',Sequence),('first_part',c.c_size_t),('part_count',c.c_size_t),
              ('class_filter',c.c_uint32),('flag_filter',c.c_uint32),('speed',c.c_uint32),
              ('sound_id',c.c_int32),('threshold',c.c_uint8),('range_start',c.c_uint8),('range_end',c.c_uint8),('flags',c.c_uint8)]
class Resources(c.Structure):
    _fields_=[('parts',c.POINTER(Animation)),('groups',c.POINTER(Group)),
              ('part_capacity',c.c_size_t),('group_capacity',c.c_size_t),('part_count',c.c_size_t),('group_count',c.c_size_t)]

def check(exe,cmp_file,folder,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;heap=0x11000000;stack=0x12008000;alloc=0x12000000;free=alloc+16;stop=alloc+32
    u.mem_map(base,0x1000000);u.mem_map(heap,0x1000000);u.mem_map(alloc,65536)
    u.mem_write(alloc,b'\xc3');u.mem_write(free,b'\xc3')
    u.mem_write(0x4fda64,struct.pack('<I',alloc));u.mem_write(0x4fda6c,struct.pack('<I',free));u.mem_write(0x4fdb50,b'\0'*4)
    cursor=heap;provided={};sound_calls=[]
    def allocate(size):
        nonlocal cursor
        ptr=cursor;cursor+=(size+15)&~15
        if cursor>=heap+0x1000000:raise ValueError('Arena exhausted')
        return ptr
    def ret(value):
        sp=u.reg_read(UC_X86_REG_ESP);address=struct.unpack('<I',u.mem_read(sp,4))[0]
        u.reg_write(UC_X86_REG_EAX,value);u.reg_write(UC_X86_REG_ESP,sp+4);u.reg_write(UC_X86_REG_EIP,address)
    def hook(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP)
        arg=struct.unpack('<I',uc.mem_read(sp+4,4))[0]
        if address==alloc:uc.reg_write(UC_X86_REG_EAX,allocate(arg))
        elif address==0x469740:
            b=provided[arg];f0,tracks,f4,samples,_=struct.unpack_from('<HHIHH',b)
            ptr=allocate(12+tracks*20+tracks*samples*16);rows=bytearray();values=bytearray()
            for t in range(tracks):
                ident,x,y,z,off=struct.unpack_from('<HhhhI',b,12+t*12)
                rows.extend(struct.pack('<H2x3fI',ident,*(v*c.c_float(.1).value for v in (x,y,z)),ptr+12+tracks*20+len(values)))
                ints=struct.unpack_from('<'+'h'*(samples*4),b,off)
                values.extend(struct.pack('<'+'f'*len(ints),*(v*2**-14 for v in ints)))
            uc.mem_write(ptr,struct.pack('<HHIHH',f0,tracks,f4,samples,0)+bytes(rows+values));ret(ptr)
        elif address==0x43ee40:
            sound_calls.append(arg&65535);ret(0x20000000+(arg&65535)*16)
    for addr in (alloc,0x469740,0x43ee40):u.hook_add(UC_HOOK_CODE,hook,begin=addr,end=addr)
    lib=c.CDLL(str(library.resolve()))
    lib.messiah_cmp_actions.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Action),c.c_size_t,c.POINTER(c.c_size_t)]
    lib.messiah_animation_archive_open.argtypes=[c.POINTER(Archive),c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t]
    lib.messiah_action_animations_build.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Action),c.POINTER(Archive),c.POINTER(Resources)]
    data=cmp_file.read_bytes();source=c.create_string_buffer(data);count=c.c_size_t()
    assert lib.messiah_cmp_actions(source,len(data),None,0,c.byref(count))==-2
    actions=(Action*count.value)();assert not lib.messiah_cmp_actions(source,len(data),actions,len(actions),c.byref(count))
    idx=(folder/'anim.idx').read_bytes();dta=(folder/'anim.dta').read_bytes();assets={}
    for n in range(0,len(idx),128):
        off,size=struct.unpack_from('<II',idx,n+120);assets.setdefault(idx[n:n+120].split(b'\0')[0],dta[off:off+size])
    ib=c.create_string_buffer(idx);db=c.create_string_buffer(dta);archive=Archive()
    assert not lib.messiah_animation_archive_open(c.byref(archive),ib,len(idx),db,len(dta))
    compared=groups=children=0;missing=[];bob=[]
    for action in actions:
        cursor=heap;provided={};sound_calls.clear();record=bytearray(data[action.record_offset:action.record_offset+52])
        n=struct.unpack_from('<I',record,32)[0];offset=action.record_offset+52+(36 if struct.unpack_from('<I',record,44)[0] else 0)
        packed=[];child_records=[];names=[]
        for j in range(n):
            child=bytearray(data[offset:offset+28]);length=struct.unpack_from('<I',child)[0];offset+=28
            name=data[offset:offset+length].split(b'\0')[0];offset+=length
            names.append(name);child_records.append(child);packed.append(assets.get(name))
        resources=Resources();status=lib.messiah_action_animations_build(source,len(data),c.byref(action),c.byref(archive),c.byref(resources))
        assert status==(-2 if n else 0)
        parts=(Animation*resources.part_count)();native_groups=(Group*resources.group_count)()
        resources.parts=parts;resources.groups=native_groups;resources.part_capacity=len(parts);resources.group_capacity=len(native_groups)
        status=lib.messiah_action_animations_build(source,len(data),c.byref(action),c.byref(archive),c.byref(resources))
        if any(b is None for b in packed):
            assert status==-1;missing.append(action.id);continue
        assert status==0, ('Native build failed',action.id)
        for j,(child,b) in enumerate(zip(child_records,packed)):
            address=base+4096+j*28;provided[address]=b
            struct.pack_into('<I',child,24,address+28 if j+1<n else 0);u.mem_write(address,bytes(child))
        struct.pack_into('<I',record,32,base+4096 if n else 0);struct.pack_into('<I',record,36,0)
        u.mem_write(base,bytes(record));u.mem_write(stack,struct.pack('<III',stop,base,action.id));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x440a70,stop,count=20000000)
        assert u.reg_read(UC_X86_REG_EIP)==stop and u.reg_read(UC_X86_REG_EAX)==base
        ptr=struct.unpack('<I',u.mem_read(base+36,4))[0];expected_sounds=[]
        for g in native_groups:
            assert ptr;original=bytes(u.mem_read(ptr,28));anim=struct.unpack_from('<I',original)[0]
            assert original[4:7]==bytes((g.threshold,g.range_start,g.range_end)),action.id
            assert struct.unpack_from('<III',original,8)==(g.speed,g.class_filter,g.flag_filter),action.id
            sound=0 if g.sound_id==-1 else 0x20000000+(g.sound_id&65535)*16
            assert struct.unpack_from('<I',original,20)[0]==sound
            if g.sound_id!=-1:expected_sounds.append(g.sound_id&65535)
            assert bytes(u.mem_read(anim,12))==struct.pack('<HHIHH',g.sequence.field0,g.sequence.track_count,g.sequence.field4,g.sequence.sample_count,g.flags)
            ptr=struct.unpack_from('<I',original,24)[0]
        assert not ptr and expected_sounds==sound_calls
        compared+=1;groups+=len(native_groups);children+=n
        if action.id in (534,586):bob.append(dict(action=action.id,parts=n,groups=len(native_groups)))
    return dict(result='PASS',actions=compared,groups=groups,parts=children,missing_archive_actions=missing,bob=bob,
        scope='Original grouping/merge with supplied expanded resources and sound lookup placeholders. No playback/audio proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('cmp',type=Path);p.add_argument('folder',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.cmp,a.folder,a.library),indent=2))
