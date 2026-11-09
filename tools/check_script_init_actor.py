"""Compare InitActor dispatch with original451460 and real pending constructor."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_actor_variables import Variables
from check_actor_pending import Entry,Pending
class Scope(c.Structure):
    _fields_=[('locals',c.c_void_p),('globals',c.c_void_p),('parameters',c.c_void_p),('local_count',c.c_size_t),('global_count',c.c_size_t),('parameter_count',c.c_size_t)]
Lookup=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(c.c_uint32))
Startup=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_int32,c.POINTER(c.c_float))
class Context(c.Structure):
    _fields_=[('locals',c.POINTER(Variables)),('globals',c.POINTER(Variables)),('pending',c.POINTER(Pending)),('current_scene',c.c_uint32),('context',c.c_void_p),('lookup',Lookup),('startup',Startup)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,131072);actor=base+1024;local=base+4096;glob=base+8192;params=base+12288;frame=base+100000;allocated=base+16384;allocator=allocated+1024
    u.mem_write(0x4fda64,struct.pack('<I',allocator));u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob));u.mem_write(0x715330,bytes(4))
    original_calls=[];native_calls=[];name=b'S1r4';scene=77
    def hook(uc,address,size,unused):
        if address not in (allocator,0x47de40,0x4450e0):return
        sp=uc.reg_read(UC_X86_REG_ESP);args=struct.unpack('<9I',uc.mem_read(sp,36))
        if address==allocator:
            assert args[1]==95;result=allocated
        elif address==0x47de40:
            original_calls.append(('scene',bytes(uc.mem_read(args[1],len(name)))));result=scene
        else:
            original_calls.append(('startup',args[1],bytes(uc.mem_read(args[3],12))))
            assert args[2]==0x71530c and args[4:7]==(0,0,0) and args[7]&255==0 and args[8]&255==1;result=0
        uc.reg_write(UC_X86_REG_EAX,result);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,args[0])
    u.hook_add(UC_HOOK_CODE,hook)
    @Lookup
    def lookup(ctx,p,n,out):native_calls.append(('scene',c.string_at(p,n)));out[0]=scene;return 0
    @Startup
    def startup(ctx,id,angles):native_calls.append(('startup',id&0xffffffff,c.string_at(angles,12)));return 0
    fn=c.CDLL(str(library.resolve())).messiah_script_init_actor_operation;fn.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(Scope)]
    rng=random.Random(2);startups=names=parameter_cases=0
    for case in range(4096):
        original_calls.clear();native_calls.clear();buffers=[];views=[]
        for address in (local,glob):
            table=bytearray(48)
            for i in range(2):
                table[i*8+2]=rng.choice([2,5]);struct.pack_into('<I',table,i*8+4,24+i*12)
                struct.pack_into('<3f',table,24+i*12,*[rng.uniform(-8192,8192) for _ in range(3)])
            table[18]=rng.choice([1,4]);struct.pack_into('<f' if table[18]==1 else '<i',table,20,rng.uniform(-30000,30000) if table[18]==1 else rng.randint(-2147483648,2147483647))
            relocated=bytearray(table)
            for i in range(2):struct.pack_into('<I',relocated,i*8+4,address+24+i*12)
            u.mem_write(address,bytes(relocated));buffers.append(c.create_string_buffer(bytes(table)));views.append(Variables(c.addressof(buffers[-1]),48,3,48))
        parameter=b''.join(struct.pack('<Hf',rng.choice([1,16,32,64,112]),i) for i in range(3));pb=c.create_string_buffer(parameter);use_params=case%3!=0;parameter_cases+=use_params
        u.mem_write(params,parameter);u.mem_write(0x5ce328,struct.pack('<I',params if use_params else 0))
        is_start=case%4==0;named=case%2==0;startups+=is_start;names+=named and not is_start
        op=bytearray(32+(len(name)+1 if named else 0));op[0]=2;op[1]=rng.choice([0,16,32,64,112])|rng.choice([0,4])|(136 if named else 0)
        struct.pack_into('<h',op,2,2 if op[1]&68 else rng.randint(-32768,32767));struct.pack_into('<i',op,4,-1 if is_start else 0);struct.pack_into('<H',op,8,1);struct.pack_into('<H',op,10,rng.randrange(65536));struct.pack_into('<i',op,16,rng.randint(-2147483648,2147483647))
        if named:struct.pack_into('<I',op,12,len(name)+1);op[32:]=name+b'\0'
        relocated=bytearray(op)
        if named:struct.pack_into('<I',relocated,12,base+32)
        u.mem_write(base,bytes(relocated));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.mem_write(actor+0x234,struct.pack('<I',19));u.mem_write(0x5d25b8,bytes(4));u.mem_write(0x4f7120,struct.pack('<I',65535));u.mem_write(0x715308,bytes(4))
        u.emu_start(0x451460,0x45ea56,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        entries=(Entry*1)();pending=Pending(entries,0,1,65535);context=Context(c.pointer(views[0]),c.pointer(views[1]),c.pointer(pending),19,None,lookup,startup)
        scope=Scope(c.addressof(buffers[0]),c.addressof(buffers[1]),c.addressof(pb) if use_params else None,3,3,3 if use_params else 0);source=c.create_string_buffer(bytes(op))
        assert not fn(c.byref(context),source,len(op),c.byref(scope)),case
        assert original_calls==native_calls,(case,original_calls,native_calls)
        for address,buffer in zip((local,glob),buffers):assert buffer.raw[24:48]==bytes(u.mem_read(address+24,24)),case
        assert pending.count==int(not is_start)
        if not is_start:
            value=entries[0];original=bytes(u.mem_read(allocated,95))
            for payload,offset in [(bytes(value.position),0),(bytes(value.matrix),12),(struct.pack('<H',value.serial),60),(struct.pack('<i',value.actor_id),62),(struct.pack('<I',value.scene),70),(struct.pack('<I',value.kind),78),(bytes([value.has_script]),82),(struct.pack('<i',value.script),83)]:assert payload==original[offset:offset+len(payload)],(case,offset)
    return dict(result='PASS',cases=4096,startup_service_cases=startups,named_pending_cases=names,parameter_cases=parameter_cases,scope='Original451460..45ea56, real operand resolvers and440cf0/420c40. Allocation, scene lookup and immediate startup constructor are services; startup internals/save restoration not tested. Pending fields and original angle-variable side effect match.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
