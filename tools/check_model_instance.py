"""Verify per-instance442510 state and private buffer allocation against original."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Instance(c.Structure):
    _fields_=[('flags',c.c_uint32),('channel_mask',c.c_uint16),('opacity',c.c_float),('factors',c.c_float*4),('auxiliary',c.c_uint8*16),('buffer_flags',c.c_uint32*2),('record_capacity',c.c_size_t),('vector_capacity',c.c_size_t),('index_capacity',c.c_size_t),('record_limit',c.c_uint16),('vector_limit',c.c_uint16),('index_limit',c.c_uint16),('records',c.c_void_p),('vectors',c.c_void_p),('indices',c.c_void_p),('pairs',c.c_void_p),('model',c.c_void_p)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);mapped=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(mapped)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,mapped)
    base=0x10000000;u.mem_map(base,0x1000000);actor=base;header=base+4096;model=base+8192;stack=base+0x10000;stop=stack+4096;alloc=stop+16;heap_start=base+0x20000;heap=heap_start;sizes=[]
    u.mem_write(0x4fda64,struct.pack('<I',alloc));u.mem_write(0x5d31e8,struct.pack('<II',base+0xf00000,100000));u.mem_write(0x5ce2fc,struct.pack('<I',1));u.mem_write(0x715380,b'\0'*4)
    def word(at):return struct.unpack('<I',u.mem_read(at,4))[0]
    def hook(uc,address,size,unused):
        nonlocal heap
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==alloc:
            length=word(sp+4);sizes.append(length);uc.reg_write(UC_X86_REG_EAX,heap);heap+=(length+15)&~15;assert heap<base+0xe00000
        uc.reg_write(UC_X86_REG_EIP,word(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    for address in (alloc,0x424660):u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    lib=c.CDLL(str(library.resolve()));lib.messiah_model_create_cached.argtypes=[c.c_void_p,c.c_size_t,c.c_void_p,c.c_size_t,c.c_float,c.c_uint,c.c_uint,c.c_uint16,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_model_destroy.argtypes=[c.c_void_p];lib.messiah_model_instance_create.argtypes=[c.c_void_p,c.c_uint8,c.c_uint16,c.c_size_t,c.POINTER(c.c_void_p)]
    lib.messiah_model_instance_get.argtypes=[c.c_void_p];lib.messiah_model_instance_get.restype=c.POINTER(Instance);lib.messiah_model_instance_destroy.argtypes=[c.c_void_p]
    resources=[];cache=c.create_string_buffer(b'\0\0')
    for nodes in (0,1):
        data=bytearray(200);struct.pack_into('<H',data,28,nodes);struct.pack_into('<II',data,32,44,184);buf=c.create_string_buffer(bytes(data));resource=c.c_void_p()
        assert not lib.messiah_model_create_cached(buf,len(data),cache,2,1,8,0,0,1000,c.byref(resource));resources.append(resource)
    rng=random.Random(442510);cases=skips=0
    try:
        for capacity in [0,1,2,3,5,100,19000,32768,54613,65535]+[rng.randrange(65536) for _ in range(118)]:
            for nodes,flags in ((0,0),(0,0x20),(1,0),(1,0x20)):
                sizes.clear();heap=heap_start
                quality=cases%3
                capacities=[rng.randrange(65536) for _ in range(3)];capacities[quality]=capacity
                u.mem_write(0x715380,struct.pack("<I",quality))
                u.mem_write(actor,b'\0'*1024);u.mem_write(actor+20,struct.pack('<I',header));u.mem_write(actor+0x18c,bytes([flags]))
                u.mem_write(header+0x11c,struct.pack('<I',model));u.mem_write(header+0x3c,struct.pack('<3H',*capacities));u.mem_write(model+28,struct.pack('<H',nodes))
                u.mem_write(stack,struct.pack('<II',stop,actor));u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x442510,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
                instance=c.c_void_p();assert not lib.messiah_model_instance_create(resources[nodes],flags,capacity,16*1024*1024,c.byref(instance))
                try:
                    v=lib.messiah_model_instance_get(instance).contents;original=bytearray(u.mem_read(word(actor+16),160));expected=bytearray(160)
                    struct.pack_into('<IH',expected,0,v.flags,v.channel_mask);struct.pack_into('<5f',expected,0x88,v.opacity,*v.factors)
                    root=word(actor+16)
                    assert word(root+8)==model and word(root+20)==actor and word(root+72)==actor+24 and word(root+76)==actor+120
                    assert bytes(u.mem_read(word(root+124),16))==bytes(v.auxiliary)
                    for at in (8,20,72,76,120,124):original[at:at+4]=b'\0'*4
                    assert original==expected,(capacity,nodes,flags,'state')
                    if flags&0x20 and not nodes:
                        assert sizes==[160,16] and not v.records and not v.vectors and not v.indices and not v.pairs;skips+=1
                    else:
                        assert sizes==[160,16,72,v.record_capacity*84,v.vector_capacity*12,v.index_capacity*16,v.vector_capacity*6],(capacity,sizes)
                        draw=word(root+120);assert struct.unpack('<2I',u.mem_read(draw,8))==tuple(v.buffer_flags)
                        assert struct.unpack('<3H',u.mem_read(draw+12,6))==(v.record_limit,v.vector_limit,v.index_limit)
                    assert v.model==resources[nodes].value
                finally:lib.messiah_model_instance_destroy(instance)
                cases+=1
    finally:
        for resource in resources:lib.messiah_model_destroy(resource)
    return dict(result='PASS',cases=cases,skipped_buffers=skips,scope='Full original442510 with allocator/log hooks, quality indices0..2 selecting distinct header capacities; shared renderer workspace pre-reserved and global fallback mesh pre-existing. All160B instance nonpointer state, symbolic actor/model bindings, auxiliary16B, private buffer allocation sizes/flags/u16 limits match. Shared/global allocation paths, pose, actor registration and rendering are not implemented by this API.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
