"""Compare full original43f1c0 linked object-animation activation, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_trigger_pass import Node
class Animation(c.Structure):
    _fields_=[('state',c.c_uint8),('mode',c.c_uint8),('frame',c.c_uint16)]
class Link(c.Structure):
    _fields_=[('animation',c.c_size_t),('has_mesh',c.c_uint8)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;meshes=base+4096;records=base+16384;stack=base+32768;stop=base+60000;u.mem_map(base,65536)
    fn=c.CDLL(str(library.resolve())).messiah_trigger_activate_chain
    fn.argtypes=[c.POINTER(Node),c.POINTER(Link),c.c_size_t,c.c_size_t,c.POINTER(Animation),c.c_size_t,c.c_uint16,c.c_uint8,c.c_uint8,c.c_size_t]
    rng=random.Random(431);absent=c.c_size_t(-1).value;changes=0
    for case in range(4096):
        n=case%17;nodes=(Node*n)();links=(Link*n)();animations=(Animation*8)();original=[]
        for i in range(8):
            a=Animation(rng.randrange(256),rng.randrange(256),rng.randrange(65536));animations[i]=a
            data=bytearray(rng.getrandbits(8) for _ in range(32));data[0]=a.state;data[2]=a.mode;struct.pack_into('<H',data,16,a.frame)
            original.append(bytes(data));u.mem_write(records+i*32,bytes(data))
        order=list(range(n));rng.shuffle(order);head=order[0] if n else absent
        for j,i in enumerate(order):
            flags=rng.getrandbits(16)|2
            if case%3==0 and j==n//2:flags&=~2
            nodes[i]=Node(order[j+1] if j+1<n else absent,0,flags,0,0)
            links[i]=Link(rng.choice(list(range(8))+[absent]),1)
            u.mem_write(base+i*68+42,struct.pack('<H',flags));u.mem_write(base+i*68+64,struct.pack('<I',0 if nodes[i].next==absent else base+nodes[i].next*68))
            u.mem_write(base+i*68+56,struct.pack('<I',meshes+i*256))
            u.mem_write(meshes+i*256+0xe4,struct.pack('<I',0 if links[i].animation==absent else records+links[i].animation*32))
        frame=rng.randrange(65536);mode=rng.randrange(256);state=rng.randrange(256)
        u.mem_write(stack,struct.pack('<IIIII',stop,0 if head==absent else base+head*68,frame,mode,state));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x43f1c0,stop,count=10000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(nodes,links,n,head,animations,8,frame,mode,state,n)
        for i in range(8):
            actual=bytearray(original[i]);actual[0]=animations[i].state;actual[2]=animations[i].mode;struct.pack_into('<H',actual,16,animations[i].frame)
            assert bytes(actual)==bytes(u.mem_read(records+i*32,32)),(case,i)
            changes+=bytes(actual)!=original[i]
    return dict(result='PASS',cases=4096,changed_animation_records=changes,scope='Full original43f1c0 without hooks. Linked order, stop at non-flag2, missing animation, shared animation references and byte/word boundaries. No animation playback or world ownership proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
