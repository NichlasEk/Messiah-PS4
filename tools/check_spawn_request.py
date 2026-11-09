"""Original44fcd0 operand/position decode; only final actor constructor intercepted."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scalar_runtime import Scope
class Request(c.Structure):
    _fields_=[('position',c.c_float*3),('actor_id',c.c_int32),('attach',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;op_ptr=actor+1024;local=actor+2048;glob=actor+4096;params=actor+8192;matrix_ptr=actor+12000;angles=actor+13000;stack=actor+49152;stop=actor+60000;u.mem_map(actor,65536)
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob));u.mem_write(actor+0x234,struct.pack('<I',123))
    captured=[]
    def hook(uc,address,size,ctx):
        sp=uc.reg_read(UC_X86_REG_ESP);a=struct.unpack('<9I',uc.mem_read(sp,36))
        assert a[3:7]==(angles,matrix_ptr,actor,123) and a[8]&255==1
        captured.append((bytes(uc.mem_read(a[2],12)),c.c_int32(a[1]).value,a[7]&255))
        uc.reg_write(UC_X86_REG_EAX,1337);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,a[0])
    u.hook_add(UC_HOOK_CODE,hook,begin=0x4450e0,end=0x4450e0)
    fn=c.CDLL(str(library.resolve())).messiah_script_spawn_request
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_uint8,c.c_uint8,c.c_int32,c.POINTER(Request)]
    rng=random.Random(0x44fcd0);world=0
    for case in range(8192):
        tables=[]
        for table in range(2):
            data=bytearray(32)
            for j in range(4):
                integer=case%3==0;data[j*8+2]=0 if integer else 1
                struct.pack_into('<i' if integer else '<f',data,j*8+4,rng.randrange(-2147483648,2147483648) if integer else rng.uniform(-10000,10000))
            tables.append(bytes(data))
        parameters=b''.join(struct.pack('<Hf',rng.choice([0,1,16]),float(j)) for j in range(4));use_params=case%4==0
        op=bytearray(32);op[0]=1
        for j,at in enumerate([2,4,12,16]):
            mode=rng.choice([0,1,16,17]);op[1]|=mode<<j
            if j==0:struct.pack_into('<h',op,at,j if mode else rng.randrange(-32768,32768))
            else:struct.pack_into('<f',op,at,float(j) if mode else rng.uniform(-10000,10000))
        attach=rng.choice([0,1,65535]);absolute=rng.choice([0,0,1,65535]);struct.pack_into('<HH',op,8,attach,absolute)
        player=case%2;override=case%3==0;view=rng.choice([-1,0,1,-2147483648]);world+=bool(absolute or player and (override or view>=0))
        matrix=(c.c_float*12)(*[rng.uniform(-2,2) for _ in range(12)]);extra=(c.c_float*3)(*[rng.uniform(-1000,1000) for _ in range(3)])
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);pb=c.create_string_buffer(parameters)
        scope=Scope(c.addressof(lb),c.addressof(gb),c.addressof(pb) if use_params else None,4,4,4 if use_params else 0)
        for ptr,data in [(local,tables[0]),(glob,tables[1]),(params,parameters),(op_ptr,bytes(op)),(matrix_ptr,bytes(matrix))]:u.mem_write(ptr,data)
        u.mem_write(0x5ce328,struct.pack('<I',params if use_params else 0));u.mem_write(0x715398,struct.pack('<I',actor if player else 0));u.mem_write(0x7fddb8,bytes([override]));u.mem_write(0x4f89d0,struct.pack('<i',view))
        u.mem_write(stack,struct.pack('<5I',stop,actor,op_ptr,matrix_ptr,angles)+bytes(extra));u.reg_write(UC_X86_REG_ESP,stack);captured.clear()
        u.emu_start(0x44fcd0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop and len(captured)==1
        out=Request();assert not fn(bytes(op),32,c.byref(scope),extra,matrix,player,override,view,c.byref(out))
        assert (bytes(out.position),out.actor_id,out.attach)==captured[0],case
    return dict(result='PASS',cases=8192,world_coordinates=world,scope='Full44fcd0 including real44d990/467080; only4450e0 constructor intercepted. Exact local/global/parameter operands, actorID, position, attach, player coordinate gates. No actor creation or timers.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
