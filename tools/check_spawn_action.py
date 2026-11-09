"""Compare native positive SpawnAction service to original dispatch and transition.
Only resource preparation and combined-class service are supplied. Selection,
PRNG, transition and rotation execute original code. No playback is claimed.
"""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from check_actor_queries import Instance
from check_action_animations import Group, Resources
from check_animation_selection import Random
from check_animation_transition import Playback
from check_scalar_runtime import Scope

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;old=base+8192;new=old+64;og=old+128;ng=og+32;oa=og+64;na=oa+16;model=base+12288;header=model+4096;ai=base+20480;frame=base+49152
    u.mem_map(base,65536);u.mem_write(base+60000,b'\xdb\xe3')
    cls=0
    def hook(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        uc.reg_write(UC_X86_REG_EAX,new if address==0x440a70 else cls)
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    for addr in (0x440a70,0x440a10):u.hook_add(UC_HOOK_CODE,hook,begin=addr,end=addr)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_actor_spawn_action
    fn.argtypes=[c.POINTER(Instance),c.POINTER(Playback),c.POINTER(Random),c.c_uint32,c.c_void_p,c.POINTER(Resources),c.c_uint32,c.c_uint16,c.c_int16,c.POINTER(c.c_uint16),c.POINTER(c.c_uint8)]
    decode=lib.messiah_script_spawn_action_decode;decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_uint32)]
    rng=random.Random(7);changed=skipped=0
    for case in range(3000):
        ob=bytearray(52);nb=bytearray(52);ob[0]=1;nb[0]=2;nb[2]=3
        ob[3]=nb[3]=8 if case%2 else 0;ob[4]=rng.randrange(20);nb[4]=rng.randrange(20)
        nb[20]=rng.choice([0,100,50,150]);nb[21]=rng.randrange(256);struct.pack_into('<h',nb,6,rng.randrange(-180,181))
        mask=rng.choice([0,0x2010,0x10,0x2000]);struct.pack_into('<I',nb,8,mask);struct.pack_into('<I',nb,36,ng)
        cls=rng.choice([0,0x2010,0x2000,0x10]);has_ai=case%5!=0
        health=rng.choice([-1,0,100]);state_bits=rng.choice([0,0x400000]);actor_flags=rng.getrandbits(32)
        requested=(0,1,2,2,2,2)[case%6];phase=rng.randrange(20)<<16;left=rng.choice([0,3]);total=4;prevframe=7
        u.mem_write(actor,b'\0'*1024);u.mem_write(old,bytes(ob));u.mem_write(new,bytes(nb))
        u.mem_write(og,struct.pack('<I',oa));u.mem_write(ng,struct.pack('<IB3xIIIII',na,255,65536,0xffffffff,0xffffffff,0,0))
        u.mem_write(oa,struct.pack('<H',20));u.mem_write(na,struct.pack('<H',30))
        u.mem_write(actor+16,struct.pack('<II',model,header));u.mem_write(model,struct.pack('<I',4));u.mem_write(header+32,struct.pack('<Hh',100,-10))
        u.mem_write(actor+0x160,struct.pack('<III',old,og,phase));u.mem_write(actor+0x16c,b'\x07')
        u.mem_write(actor+0x170,struct.pack('<HHH2xI',left,total,prevframe,og));u.mem_write(actor+0x182,struct.pack('<HH',1,99))
        u.mem_write(actor+0x188,struct.pack('<I',actor_flags));u.mem_write(actor+0x194,struct.pack('<I',state_bits));u.mem_write(actor+0x1dc,struct.pack('<h',health))
        u.mem_write(actor+0x19c,struct.pack('<H',100));u.mem_write(actor+0x1a4,struct.pack('<f',-10))
        u.mem_write(actor+0x258,struct.pack('<I',ai if has_ai else 0));u.mem_write(ai+0x160,struct.pack('<I',cls))
        native=Instance();native.current_action=1;native.has_ai=has_ai;native.ai_class=cls;native.state=state_bits;native.actor_flags=actor_flags;native.core.health=health;native.core.body_radius=100;native.core.body_offset=-10
        oldgroup=Group();oldgroup.sequence.field0=20;groups=(Group*1)();groups[0].sequence.field0=30;groups[0].threshold=255;groups[0].class_filter=groups[0].flag_filter=0xffffffff
        resources=Resources();resources.groups=groups;resources.group_capacity=resources.group_count=1
        oldbuf=c.create_string_buffer(bytes(ob));newbuf=c.create_string_buffer(bytes(nb));play=Playback(c.addressof(oldbuf),c.pointer(oldgroup),c.pointer(oldgroup),phase,4,left,total,prevframe,1,100,-10)
        random_state=Random((c.c_uint32*3)(*(rng.getrandbits(32) for _ in range(3))));u.mem_write(0x4f70dc,bytes(random_state))
        prev=c.c_uint16(99);ordinal=c.c_uint8(7)
        op=bytearray(32);op[0]=7;struct.pack_into('<I',op,4,requested);source=c.create_string_buffer(bytes(op));u.mem_write(base,bytes(op))
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.emu_start(base+60000,base+60002,count=1);u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.emu_start(0x458d70,0x45ea56,count=5000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        ident=c.c_uint32();assert not decode(source,32,None,c.byref(ident)) and ident.value==requested
        assert not fn(c.byref(native),c.byref(play),c.byref(random_state),ident,newbuf,c.byref(resources),cls,100,-10,c.byref(prev),c.byref(ordinal))
        def read(off,fmt):return struct.unpack(fmt,u.mem_read(actor+off,struct.calcsize(fmt)))[0]
        assert native.current_action==read(0x182,'<H') and prev.value==read(0x184,'<H') and ordinal.value==read(0x16c,'<B')
        assert native.actor_flags==read(0x188,'<I') and native.core.body_radius==read(0x19c,'<H')
        assert struct.pack('<f',native.core.body_offset)==bytes(u.mem_read(actor+0x1a4,4))
        assert play.phase==read(0x168,'<I') and play.blend_left==read(0x170,'<H') and play.blend_total==read(0x172,'<H') and play.previous_frame==read(0x174,'<H')
        assert bytes(play.rotation)==bytes(u.mem_read(actor+0xd8,48)) and bytes(random_state)==bytes(u.mem_read(0x4f70dc,12))
        assert play.model_flags==struct.unpack('<I',u.mem_read(model,4))[0]
        if native.current_action==2:changed+=1
        else:skipped+=1
    u.hook_add(UC_HOOK_CODE,lambda uc,a,s,d: uc.emu_stop(),begin=0x458df2,end=0x458df2)
    for case in range(1500):
        flags=(0,1,16)[case%3];raw_value=rng.randrange(-2147483648,2147483648) if not flags else 0
        bits=rng.choice([0,0x80000000,0x7f800000,0xff800000,0x7fc00000,rng.getrandbits(32)])
        entry=struct.pack('<HBBI',0,(0,1,4)[case%3],0,bits)
        lb=c.create_string_buffer(entry);gb=c.create_string_buffer(entry)
        scope=Scope(c.addressof(lb),c.addressof(gb),None,1,1,0)
        local=base+25000;glob=base+26000
        u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
        u.mem_write(local,entry);u.mem_write(glob,entry)
        op=bytearray(32);op[0]=7;op[1]=flags;struct.pack_into('<i',op,4,raw_value)
        source=c.create_string_buffer(bytes(op));u.mem_write(base,bytes(op))
        u.emu_start(base+60000,base+60002,count=1);u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,frame-8192)
        u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.emu_start(0x458d70,0x458df2,count=2000);assert u.reg_read(UC_X86_REG_EIP)==0x458df2
        ident=c.c_uint32();assert not decode(source,32,c.byref(scope),c.byref(ident))
        assert ident.value==u.reg_read(UC_X86_REG_EAX)
    return dict(result='PASS',operand_cases=1500,cases=3000,changed=changed,skipped=skipped,scope='Positive unconstrained SpawnAction dispatch/selection/transition; resource preparation and linked-class collection supplied. No pose playback.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
