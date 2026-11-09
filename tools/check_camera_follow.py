"""Check ordinary actor-follow target selection against original x86 instructions."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path

def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw); image=pe.get_memory_mapped_image()
    u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536)
    camera=base;actor=base+4096;stack=base+32768
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_camera_actor_follow
    fixed=lib.messiah_camera_fixed_source;fixed.argtypes=[c.c_void_p]*3
    linked=lib.messiah_camera_actor_linked;linked.argtypes=[c.c_void_p]*3
    fn.argtypes=[c.c_void_p,c.c_void_p,c.c_uint16,c.c_void_p,c.c_void_p,c.c_void_p]
    rng=random.Random(0x4c0890)
    for case in range(4096):
        pos=struct.pack('<3f',*(rng.uniform(-10000,10000) for _ in range(3)))
        matrix=struct.pack('<12f',*(rng.uniform(-2,2) for _ in range(12)))
        euler=struct.pack('<3f',*(rng.uniform(-8192,8192) for _ in range(3)))
        if case%16==0:euler=bytes(12)
        pairs=struct.pack('<4f',*(rng.uniform(-1000,1000) for _ in range(4)))
        distance,angle,target_distance,target_angle=struct.unpack('<4f',pairs)
        height=rng.randrange(65536)
        before=bytearray([0xa5]*512)
        for off,b in [(0x94,euler),(0x1a4,struct.pack('<f',distance)),(0x1ac,struct.pack('<f',angle)),(0x1b4,struct.pack('<f',target_distance)),(0x1bc,struct.pack('<f',target_angle))]:before[off:off+len(b)]=b
        u.mem_write(camera,bytes(before));u.mem_write(actor+0x18,pos);u.mem_write(actor+0x78,matrix);u.mem_write(actor+0x19c,struct.pack('<H',height))
        for reg,value in [(UC_X86_REG_ESP,stack),(UC_X86_REG_EBP,camera),(UC_X86_REG_EBX,actor)]:u.reg_write(reg,value)
        u.emu_start(0x4c0890,0x4c0a0f,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==0x4c0a0f
        after=bytes(u.mem_read(camera,512))
        expected=b''.join(after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)])
        props=c.create_string_buffer(struct.pack('<fI8f',123,20,0,0,distance,angle,0,0,target_distance,target_angle))
        out=c.create_string_buffer(40)
        args=[c.create_string_buffer(pos),c.create_string_buffer(matrix),height,c.create_string_buffer(euler),props]
        assert fn(*args,out)==0
        assert out.raw==expected,(case,struct.unpack('<10f',out.raw),struct.unpack('<10f',expected))
        alias=c.create_string_buffer(matrix,48)
        assert fn(args[0],alias,height,args[3],props,alias)==0 and alias.raw[:40]==expected
        # Only the documented camera fields are written by this block.
        restored=bytearray(after)
        for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)]:restored[a:a+n]=before[a:a+n]
        assert restored==before
        # Execute the linked branch using same actor and a full affine matrix.
        other=base+8192;u.mem_write(other+0x78,matrix)
        u.reg_write(UC_X86_REG_ECX,other);u.reg_write(UC_X86_REG_EBX,actor)
        u.reg_write(UC_X86_REG_EBP,camera);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4c07fb,0x4c0881,count=3000)
        assert u.reg_read(UC_X86_REG_EIP)==0x4c0881
        assert linked(args[0],args[1],out)==0
        linked_after=bytes(u.mem_read(camera,512))
        linked_expected=b''.join(linked_after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)])
        assert out.raw==linked_expected,('linked',case)
        restored=bytearray(linked_after)
        for a,n in [(0x4c,12),(0x70,12)]:restored[a:a+n]=after[a:a+n]
        assert restored==after
        u.mem_write(other+0x9c,matrix);u.mem_write(0x7fddc8,struct.pack('<I',other));u.mem_write(0x7fddbc,pos)
        u.reg_write(UC_X86_REG_EBP,camera);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4bfafc,0x4bfbaa,count=3000)
        assert u.reg_read(UC_X86_REG_EIP)==0x4bfbaa
        assert fixed(args[0],args[1],out)==0
        fixed_after=bytes(u.mem_read(camera,512))
        assert out.raw==b''.join(fixed_after[a:a+n] for a,n in [(0x34,12),(0x4c,12),(0x70,12),(0x1c4,4)]),('fixed',case)
    out=c.create_string_buffer(bytes([0x5a])*40,40)
    props=c.create_string_buffer(40)
    assert fn(args[0],args[1],height,args[3],props,out)==-1
    assert out.raw==bytes([0x5a])*40
    props=args[4]
    bad=c.create_string_buffer(struct.pack('<3f',float('nan'),0,0))
    assert fn(bad,args[1],height,args[3],props,out)==-1 and out.raw==bytes([0x5a])*40
    return dict(result='PASS',cases=4096,linked_cases=4096,fixed_cases=4096,scope='Fixed4bfafc..4bfbaa target calculation also exact. Linked4c07fb..4c0881 also exact including preserved reference/clearance. Original4c0890..4c0a0f with real420c40/420220/467020, no hooks; all40 output bytes exact and surrounding camera unchanged. Native alias and error checks. Three target branches only; full mode selection/common tail/frame lifecycle excluded.')

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
