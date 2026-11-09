"""Compare positive action transitions with original 446710.
Preparation/class/selection services are supplied; rotation executes original code.
All phase, blend, radius, offset and model dirty writes execute original code.
"""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_action_animations import Group
class Playback(c.Structure):
    _fields_=[('action',c.c_void_p),('group',c.POINTER(Group)),('previous_group',c.POINTER(Group)),
        ('phase',c.c_uint32),('model_flags',c.c_uint32),('blend_left',c.c_uint16),('blend_total',c.c_uint16),
        ('previous_frame',c.c_uint16),('current_action',c.c_uint16),('body_radius',c.c_uint16),('body_offset',c.c_float),('rotation',c.c_float*12)]
class Effect(c.Structure):
    _fields_=[('rotate',c.c_uint8),('radians',c.c_float)]

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;old=actor+4096;new=old+64;og=old+128;ng=og+32;oa=og+64;na=oa+16;model=actor+8192;header=model+4096;stack=actor+60000;stop=actor+65000
    u.mem_map(actor,65536);rotation=[]
    def hook(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP);ret=struct.unpack('<I',uc.mem_read(sp,4))[0]
        if address==0x420b80:
            rotation.append(bytes(uc.mem_read(sp+4,4)))
            assert struct.unpack('<I',uc.mem_read(sp+8,4))[0]==actor+0xd8
            return
        uc.reg_write(UC_X86_REG_EAX,ng if address==0x440910 else 0)
        uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,ret)
    for addr in (0x440a70,0x440a10,0x440910,0x420b80):u.hook_add(UC_HOOK_CODE,hook,begin=addr,end=addr)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_animation_transition
    fn.argtypes=[c.POINTER(Playback),c.c_void_p,c.POINTER(Group),c.c_uint16,c.c_int16,c.POINTER(Effect)]
    rng=random.Random(0x446710);rotations=retained=blends=0
    for case in range(5000):
        ob=bytearray(52);nb=bytearray(52)
        struct.pack_into('<H',nb,0,rng.randrange(65536));nb[2]=rng.randrange(128)
        ob[3]=8 if case%3 else 0;nb[3]=8 if case%4 else 0;ob[4]=rng.randrange(256);nb[4]=rng.randrange(256)
        old_rotation=rng.randrange(-32768,32768);new_rotation=rng.choice([0,old_rotation,rng.randrange(-32768,32768)])
        struct.pack_into('<h',ob,6,old_rotation);struct.pack_into('<h',nb,6,new_rotation)
        nb[20]=rng.choice([0,100,rng.randrange(256)]);nb[21]=rng.randrange(256)
        phase=rng.choice([0,65536,rng.getrandbits(32)]);left=rng.choice([0,rng.randrange(1,65536)])
        total=rng.randrange(65536);frame=rng.randrange(65536);flags=rng.getrandbits(32)
        radius=rng.randrange(65536);offset=rng.randrange(-32768,32768)
        oldlen=rng.randrange(1,65536);newlen=rng.randrange(65536)
        native_old=Group();native_new=Group();native_old.sequence.field0=oldlen;native_new.sequence.field0=newlen
        have_old=case%7!=0 or bool(ob[3]&nb[3]&8)
        oldbuf=c.create_string_buffer(bytes(ob));newbuf=c.create_string_buffer(bytes(nb))
        state=Playback(c.addressof(oldbuf),c.pointer(native_old) if have_old else None,c.pointer(native_new),phase,flags,left,total,frame,0,1,2)
        effect=Effect();rotation.clear()
        u.mem_write(actor,b'\0'*1024);u.mem_write(old,bytes(ob));u.mem_write(new,bytes(nb))
        u.mem_write(og,struct.pack('<I',oa));u.mem_write(ng,struct.pack('<I',na))
        u.mem_write(oa,struct.pack('<H',oldlen));u.mem_write(na,struct.pack('<H',newlen))
        u.mem_write(actor+16,struct.pack('<II',model,header));u.mem_write(model,struct.pack('<I',flags))
        u.mem_write(header+32,struct.pack('<Hh',radius,offset))
        u.mem_write(actor+0x160,struct.pack('<III',old,og if have_old else 0,phase))
        u.mem_write(actor+0x170,struct.pack('<HHH2xI',left,total,frame,ng))
        u.mem_write(stack,struct.pack('<III',stop,actor,new));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x446710,stop,count=1000)
        assert u.reg_read(UC_X86_REG_EIP)==stop
        assert not fn(c.byref(state),newbuf,c.byref(native_new),radius,offset,c.byref(effect))
        def value(off,fmt):return struct.unpack(fmt,u.mem_read(actor+off,struct.calcsize(fmt)))[0]
        assert state.phase==value(0x168,'<I'), ('phase',case,state.phase,value(0x168,'<I'))
        assert state.blend_left==value(0x170,'<H') and state.blend_total==value(0x172,'<H')
        assert state.previous_frame==value(0x174,'<H') and state.current_action==value(0x182,'<H')
        assert state.body_radius==value(0x19c,'<H') and struct.pack('<f',state.body_offset)==bytes(u.mem_read(actor+0x1a4,4)),('body',case)
        assert state.model_flags==struct.unpack('<I',u.mem_read(model,4))[0]
        assert state.action==c.addressof(newbuf) and c.addressof(state.group.contents)==c.addressof(native_new)
        previous=c.addressof(native_old) if value(0x178,'<I')==og else c.addressof(native_new)
        assert c.addressof(state.previous_group.contents)==previous
        assert bytes(state.rotation)==bytes(u.mem_read(actor+0xd8,48)),('rotation matrix',case)
        assert effect.rotate==bool(rotation) and (not rotation or struct.pack('<f',effect.radians)==rotation[0])
        rotations+=bool(rotation);retained+=bool(ob[3]&nb[3]&8);blends+=bool(have_old and not left)
    return dict(result='PASS',transitions=5000,phase_retained=retained,new_blends=blends,rotation_requests=rotations,
        scope='Positive-type transitions with prepared/selected resources supplied. Original rotation matrix included; no playback or renderer proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
