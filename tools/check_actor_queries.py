"""Compare initialized actor field queries with the original dispatcher."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from check_cmp_actors import Actor
from check_actor_core import Core
from check_actor_variables import Variables

class Instance(c.Structure):
    _fields_=[('definition',Actor),('core',Core),('variables',Variables),('model',c.c_float*3),
              ('state',c.c_uint32),('actor_flags',c.c_uint32),('initial_action',c.c_uint16),('field18e',c.c_uint8),('rank',c.c_uint8),('ai_class',c.c_uint32),('current_action',c.c_uint16),('has_ai',c.c_uint8),('active_time',c.c_uint32),('field214',c.c_uint16),('runtime_id',c.c_int16),('header_class',c.c_uint32)]

def check(executable,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    actor=0x10000000;stack=actor+32768;output=actor+4096;stop=actor+61440
    uc.mem_map(actor,65536)
    lib=c.CDLL(str(library.resolve()))
    fraction_percent=lib.messiah_contact_distance_percent
    fraction_percent.argtypes=[c.c_float]
    fraction_percent.restype=c.c_int32
    fn=lib.messiah_actor_query
    fn.argtypes=[c.POINTER(Instance),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    header=actor+8192;uc.mem_write(actor+0x14,struct.pack('<I',header))
    rng=random.Random(4);count=0
    for case in range(1024):
        state=Instance();state.core.flags=rng.getrandbits(32);state.state=rng.getrandbits(32);state.actor_flags=rng.getrandbits(32)
        state.core.header_flags=rng.getrandbits(16);state.core.type=case%256
        state.core.body_radius=rng.getrandbits(16);state.core.feet_radius=0 if case%2 else rng.getrandbits(16)
        float_bits=rng.getrandbits(32)
        if float_bits&0x7f800000==0x7f800000:float_bits^=0x00800000
        state.core.feet_offset=struct.unpack('<f',struct.pack('<I',float_bits))[0]
        state.core.health=(-32768,-1,0,32767)[case%4];state.definition.actor_id=rng.randrange(-32768,32768);state.runtime_id=rng.randrange(-32768,32768)
        state.active_time=(0,0x7fffffff,0x80000000,0xffffffff)[case%4];state.field214=case*65%65536
        state.current_action=(0,1,32768,65535)[case%4] if case<16 else rng.getrandbits(16)
        state.initial_action=state.current_action^65535
        state.header_class=rng.getrandbits(32);state.ai_class=~state.header_class&0xffffffff
        uc.mem_write(header+0x104,struct.pack('<I',state.header_class))
        mask=(0,-1,-2147483648,rng.randrange(-2147483648,2147483648))[case%4]
        for offset,fmt,value in ((0x182,'H',state.current_action),(0x190,'I',state.active_time),(0x214,'H',state.field214),(8,'I',state.core.flags),(0x194,'I',state.state),(0x188,'I',state.actor_flags),
            (0x180,'H',state.core.header_flags),(0x18d,'B',state.core.type),(0x19c,'H',state.core.body_radius),
            (0x1b0,'f',state.core.feet_offset),(0x19e,'H',state.core.feet_radius),(0x1dc,'h',state.core.health),(0x17e,'h',state.runtime_id)):
            uc.mem_write(actor+offset,struct.pack('<'+fmt,value))
        for query in (1,2,3,4,7,16,22,31,43,45,46,47,50,52,66,67):
            uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,query,mask,output));uc.reg_write(UC_X86_REG_ESP,stack)
            uc.emu_start(0x44e1f0,stop,timeout=100000,count=1000)
            if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original bound')
            expected=c.c_int32(uc.reg_read(UC_X86_REG_EAX)).value;actual=c.c_int32()
            if fn(c.byref(state),query,mask,c.byref(actual)) or actual.value!=expected:raise ValueError(f'Mismatch {case}/{query}')
            count+=1
        # VAIhaslockedonactor tests the nearby actor pointer; its value is never dereferenced.
        selected=(0,actor,0xffffffff,0x80000000)[case%4]
        uc.mem_write(actor+0x23c,struct.pack('<I',selected))
        uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,241,mask,output))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x44e1f0,stop,count=1000)
        assert uc.reg_read(UC_X86_REG_EIP)==stop
        assert uc.reg_read(UC_X86_REG_EAX)==bool(selected)
        fraction=(0., .25, .999, 1., -1., 1.01, -.019, 1e20)[case] if case<8 else state.core.feet_offset
        uc.mem_write(actor+0x1c4,struct.pack('<f',fraction))
        uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,25,mask,output))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x44e1f0,stop,count=1000)
        assert uc.reg_read(UC_X86_REG_EIP)==stop
        assert fraction_percent(fraction)==c.c_int32(uc.reg_read(UC_X86_REG_EAX)).value
        # The host probe owns the verified SpawnAction history outside Instance.
        # Check the original VOAction read independently, including mask ignoring.
        previous=(0,1,32768,65535)[case%4] if case<16 else rng.getrandbits(16)
        uc.mem_write(actor+0x184,struct.pack('<H',previous))
        uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,61,mask,output))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x44e1f0,stop,timeout=100000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop or uc.reg_read(UC_X86_REG_EAX)!=previous:
            raise ValueError(f'Original previous-action read mismatch {case}')
        ordinal=case&255
        uc.mem_write(actor+0x16c,bytes([ordinal]))
        uc.mem_write(stack,struct.pack('<IIIIiI',stop,actor,0,75,mask,output))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x44e1f0,stop,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop or uc.reg_read(UC_X86_REG_EAX)!=ordinal:
            raise ValueError(f'Original animation ordinal mismatch {case}')
    return dict(locked_actor_original_reads=1024,contact_distance_comparisons=1024,original_animation_ordinal_reads=1024,result='PASS',comparisons=count,queries=16,original_previous_action_reads=1024,scope='Original44e1f0 on explicit actor snapshots; exact integer query results. Not full constructor/gameplay verification.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.executable,a.library),indent=2))
