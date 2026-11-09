"""Compare original type22, scalar resolution and rotation rebuilding; only free is hooked."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Rotation(c.Structure):
    _fields_=[('mode',c.c_uint16),('node',c.c_uint16),('angles',c.c_float*3),('matrix',c.c_float*12)]
class Rotations(c.Structure):
    _fields_=[('entries',c.POINTER(Rotation)),('count',c.c_size_t),('capacity',c.c_size_t)]
class Scope(c.Structure):
    _fields_=[('locals',c.c_void_p),('globals',c.c_void_p),('parameters',c.c_void_p),('local_count',c.c_size_t),('global_count',c.c_size_t),('parameter_count',c.c_size_t)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;actor=base;model=base+1024;op_ptr=base+2048;nodes=base+4096;locals_=base+8192;globals_=base+9216;frame=base+49152;stack=frame-8192;free=base+60000;u.mem_map(base,65536)
    freed=[]
    def hook(uc,address,size,context):
        if address==free:
            sp=uc.reg_read(UC_X86_REG_ESP);ret,ptr=struct.unpack('<II',uc.mem_read(sp,8));freed.append(ptr)
            uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    u.hook_add(UC_HOOK_CODE,hook,begin=free,end=free);u.mem_write(0x4fda6c,struct.pack('<I',free))
    u.mem_write(actor+0x10,struct.pack('<I',model));u.mem_write(actor+0x218,struct.pack('<I',locals_));u.mem_write(0x5d25c8,struct.pack('<I',globals_));u.mem_write(0x5ce328,bytes(4))
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_model_rotations_scale;fn.argtypes=[c.POINTER(Rotations),c.c_void_p,c.c_size_t,c.POINTER(Scope),c.c_size_t]
    rng=random.Random(22);removed=0;changed=0
    for case in range(8192):
        count=case%5;items=(Rotation*4)()
        for i in range(count):
            items[i].mode=i+10;items[i].node=i%2
            items[i].angles[:]=[rng.choice([-10,-1,-0.5,0,0.5,1,10,rng.uniform(-1000,1000)]) for _ in range(3)]
            items[i].matrix[:]=[float(j+1) for j in range(12)]
            blob=bytes(items[i])+struct.pack('<I',nodes+(i+1)*128 if i+1<count else 0);u.mem_write(nodes+i*128,blob)
        u.mem_write(model+0x18,struct.pack('<I',nodes if count else 0))
        identifier=rng.choice([-1,0,1,2,65535]);factor=rng.choice([0,0.5,0.95,1,2,-1])
        op=bytearray(32);op[0]=22;struct.pack_into('<hf',op,2,identifier if identifier<32768 else -1,factor)
        local_data=bytearray(16);global_data=bytearray(16)
        for data in [local_data,global_data]:
            data[2]=data[10]=1;struct.pack_into('<f',data,4,factor);struct.pack_into('<f',data,12,float(identifier))
        if case%3==1:op[1]=3;struct.pack_into('<hf',op,2,1,0.)
        if case%3==2:op[1]=0x30;struct.pack_into('<hf',op,2,1,0.)
        lb=c.create_string_buffer(bytes(local_data));gb=c.create_string_buffer(bytes(global_data));scope=Scope(c.addressof(lb),c.addressof(gb),None,2,2,0)
        u.mem_write(locals_,bytes(local_data));u.mem_write(globals_,bytes(global_data));u.mem_write(op_ptr,bytes(op))
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',op_ptr));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack);freed.clear()
        before=bytes(items);u.emu_start(0x45b400,0x45ea56,count=10000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        state=Rotations(items,count,4);assert not fn(c.byref(state),bytes(op),32,c.byref(scope),4)
        pointer=struct.unpack('<I',u.mem_read(model+0x18,4))[0];expected=[]
        while pointer:
            assert len(expected)<4;expected.append(bytes(u.mem_read(pointer,64)));pointer=struct.unpack('<I',u.mem_read(pointer+64,4))[0]
        assert state.count==len(expected) and b''.join(bytes(items[i]) for i in range(state.count))==b''.join(expected),case
        assert len(freed)==count-state.count;removed+=len(freed);changed+=bytes(items)!=before
    return dict(result='PASS',cases=8192,removed=removed,changed=changed,scope='Original45b400..45ea56 including44d990 and420c40; free-only hook. Empty/missing/first-duplicate, local/global/immediate selectors, positive/negative factors, strict removal limits and exact matrices.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
