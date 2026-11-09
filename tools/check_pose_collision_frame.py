"""Compare actor collision coordinate stages with original x87 code, no query."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Frame(c.Structure):
    _fields_=[(n,c.c_float*3) for n in ('start','end','previous_offset','current_offset')]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBX,UC_X86_REG_EIP
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    actor=0x10000000;stack=actor+32768;u.mem_map(actor,65536)
    lib=c.CDLL(str(library.resolve()));f=c.POINTER(c.c_float)
    lib.messiah_pose_collision_prepare.argtypes=[f,f,f,f,f,c.POINTER(Frame)]
    lib.messiah_pose_collision_finish.argtypes=[c.POINTER(Frame),f,c.POINTER(Frame)]
    rng=random.Random(0x462904);roundtrips=0
    def vector(n,scale):return (c.c_float*n)(*[rng.uniform(-scale,scale) for _ in range(n)])
    for i in range(8192):
        previous=vector(3,1e5);current=vector(3,1e5);offset=vector(3,1000)
        pm=vector(12,10);cm=vector(12,10);response=vector(3,1e5)
        for addr,data in [(actor+0x30,previous),(actor+0x18,current),(actor+0x1ac,offset),(actor+0xa8,pm),(actor+0x78,cm)]:u.mem_write(addr,bytes(data))
        u.reg_write(UC_X86_REG_EBX,actor);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x462904,0x4629a5,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x4629a5
        state=Frame();assert not lib.messiah_pose_collision_prepare(previous,current,offset,pm,cm,c.byref(state))
        for name,addr in [('start',actor+0x30),('end',actor+0x18),('previous_offset',stack+0x194),('current_offset',stack+0x128)]:
            assert bytes(getattr(state,name))==bytes(u.mem_read(addr,12)),(i,name)
        u.mem_write(actor+0x18,bytes(response))
        u.emu_start(0x462a74,0x462acc,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x462acc
        assert not lib.messiah_pose_collision_finish(c.byref(state),response,c.byref(state))
        assert bytes(state.start)==bytes(u.mem_read(actor+0x30,12)),(i,'restored start')
        assert bytes(state.end)==bytes(u.mem_read(actor+0x18,12)),(i,'resolved end')
        roundtrips+=bytes(state.start)!=bytes(previous)
    # Native error contract and aliasing. Ignored translation may be nonfinite.
    before=bytes(state);offset[0]=float('nan')
    assert lib.messiah_pose_collision_prepare(previous,current,offset,pm,cm,c.byref(state))==-1
    assert bytes(state)==before
    response[0]=float('inf')
    assert lib.messiah_pose_collision_finish(c.byref(state),response,c.byref(state))==-1
    assert bytes(state)==before
    offset[0]=0;pm[9]=cm[11]=float('nan')
    assert not lib.messiah_pose_collision_prepare(state.start,state.end,offset,pm,cm,c.byref(state))
    return dict(result='PASS',cases=8192,rounded_previous_positions=roundtrips,scope='Original462904..4629a5 including full467020 and462a74..462acc; byte-exact endpoints/offsets, arbitrary response. Collision query and actor branch selection not tested.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
