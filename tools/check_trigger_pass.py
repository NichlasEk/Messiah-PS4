"""Compare full original4400b0 outer pass; inner43f720 is an explicit test callback."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Node(c.Structure):
    _fields_=[('next',c.c_size_t),('state',c.c_uint16),('flags',c.c_uint16),('distance',c.c_int16),('height',c.c_uint16)]
class Pass(c.Structure):
    _fields_=[('actor_flags',c.c_uint32),('header_flags',c.c_uint16),('camera_trigger',c.c_size_t),('distance',c.c_float),('height',c.c_float)]
Visit=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.POINTER(c.c_uint8))
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;scene=actor+4096;table=actor+8192;camera=actor+16384;stack=actor+32768;stop=actor+60000
    u.mem_map(actor,65536)
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,value):u.mem_write(a,struct.pack('<I',value))
    actual_calls=[];expected_calls=[];hits=[]
    def hook(uc,address,size,data):
        if address!=0x43f720:return
        sp=uc.reg_read(UC_X86_REG_ESP);ptr=read(sp+4);i=(ptr-table)//68
        assert read(sp+8)==actor and read(sp+12)&255==1
        assert not struct.unpack('<H',uc.mem_read(ptr+40,2))[0]&0x8000
        expected_calls.append(i)
        uc.reg_write(UC_X86_REG_EAX,hits[i]);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    @Visit
    def visit(context,index,out):
        actual_calls.append(index);assert not nodes[index].state&0x8000;out[0]=hits[index];return 0
    fn=c.CDLL(str(library.resolve())).messiah_trigger_pass
    fn.argtypes=[c.c_uint16,c.POINTER(Node),c.c_size_t,c.c_size_t,c.POINTER(Pass),Visit,c.c_void_p,c.c_size_t]
    rng=random.Random(4400);absent=c.c_size_t(-1).value
    for case in range(4096):
        n=rng.randrange(9);nodes=(Node*n)();order=list(range(n));rng.shuffle(order)
        head=order[0] if n else absent;selected=rng.choice(order+[absent]);count=rng.choice([0,n,65535])
        state=Pass(rng.getrandbits(32),rng.getrandbits(16),selected,123.5,-456.5)
        hits=[rng.choice([0,1,128,255]) for _ in range(n)];actual_calls.clear();expected_calls.clear()
        for j,i in enumerate(order):
            nodes[i]=Node(order[j+1] if j+1<n else absent,rng.getrandbits(16),rng.getrandbits(16),rng.choice([0,-32768,-1,32767]),rng.choice([0,1,32768,65535]))
            ptr=table+i*68;node=nodes[i]
            u.mem_write(ptr+40,struct.pack('<HH',node.state,node.flags));u.mem_write(ptr+48,struct.pack('<hH',node.distance,node.height))
            put(ptr+64,0 if node.next==absent else table+node.next*68)
        put(actor+0x188,state.actor_flags);u.mem_write(actor+0x180,struct.pack('<H',state.header_flags))
        u.mem_write(scene+20,struct.pack('<H',count));put(scene+88,0 if head==absent else table+head*68)
        put(0x5d2574,0 if selected==absent else table+selected*68);put(0x5ce300,camera)
        u.mem_write(camera+0x1b0,struct.pack('<f',state.distance));u.mem_write(camera+0x1a8,struct.pack('<f',state.height))
        u.mem_write(stack,struct.pack('<III',stop,actor,scene));u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x4400b0,stop,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(count,nodes,n,head,c.byref(state),visit,None,n)
        assert actual_calls==expected_calls
        assert state.actor_flags==read(actor+0x188)
        pointer=read(0x5d2574);assert state.camera_trigger==((pointer-table)//68 if pointer else absent)
        assert struct.pack('<f',state.distance)==bytes(u.mem_read(camera+0x1b0,4))
        assert struct.pack('<f',state.height)==bytes(u.mem_read(camera+0x1a8,4))
        for i in range(n):assert nodes[i].state==struct.unpack('<H',u.mem_read(table+i*68+40,2))[0]
    return dict(result='PASS',cases=4096,scope='Complete4400b0 with only43f720 replaced by explicit hit callback; compares visit order, trigger state, actor flags and shared camera restoration. Does not verify inner trigger effects.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
