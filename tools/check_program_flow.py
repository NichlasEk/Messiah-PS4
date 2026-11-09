"""Compare native traversal with original x86; engine actions are trace stubs."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from cmp import reconstruct_links


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EAX, UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+0x10000;glob=actor+4096;result_addr=glob+256
    stack=base+0x30000;stop=base+0x3f000
    uc.mem_map(base,0x40000);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    uc.mem_write(glob,struct.pack('<HBBf',0,1,0,1.0))
    original_trace=[]
    def hook(emu,address,size,user):
        sp=emu.reg_read(UC_X86_REG_ESP)
        if address==0x451270:
            arg=struct.unpack('<I',emu.mem_read(sp+8,4))[0];index=(arg-base)//32
            original_trace.append(('action',index))
            emu.reg_write(UC_X86_REG_EAX,index+10)
            emu.reg_write(UC_X86_REG_EIP,struct.unpack('<I',emu.mem_read(sp,4))[0])
            emu.reg_write(UC_X86_REG_ESP,sp+4)
        elif address==0x44d510:
            node=struct.unpack('<I',emu.mem_read(sp+4,4))[0]
            original_trace.append(('condition',(node-base)//32))
    uc.hook_add(UC_HOOK_CODE,hook,begin=0x451270,end=0x451270)
    uc.hook_add(UC_HOOK_CODE,hook,begin=0x44d510,end=0x44d510)
    class Links(c.Structure):
        _fields_=[('next',c.c_size_t),('field20',c.c_size_t),('field24',c.c_size_t)]
    callback=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_size_t,c.POINTER(c.c_int))
    native=c.CDLL(str(library.resolve()))
    native.messiah_program_run.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Links),c.c_size_t,
        c.c_uint8,c.POINTER(c.c_size_t),c.c_void_p,callback,callback,c.POINTER(c.c_int),c.POINTER(c.c_size_t)]
    native.messiah_program_run.restype=c.c_int
    native.messiah_scalar_condition.argtypes=[c.c_uint8,c.c_float,c.c_float,c.POINTER(c.c_int)]
    native.messiah_program_links.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Links),c.c_size_t]
    rng=random.Random(0x461460);programs=nodes_total=events=0
    for trial in range(150):
        nodes=[]
        def add(level,kind,join=255):
            n=bytearray(32);n[0]=level;n[1]=kind;n[2]=1;n[3]=join;n[10]=0x10
            struct.pack_into('<f',n,12,float(rng.randrange(2)))
            struct.pack_into('<I',n,16,rng.randrange(2))
            nodes.append(n)
        def block(level):
            for _ in range(rng.randint(1,5)):
                if level>=3 or rng.random()<0.4:add(level,0);continue
                if rng.random()<0.25:add(level,rng.choice([3,6]))
                else:
                    for _ in range(rng.randrange(3)):add(level,1,rng.choice([35,36]))
                    add(level,rng.choice([1,2]))
                block(level+1)
        block(0)
        packed=b''.join(nodes);links=(Links*len(nodes))()
        if native.messiah_program_links(packed,len(packed),links,len(nodes)):raise ValueError('links failed')
        storage=bytearray(packed)
        for i,targets in enumerate(reconstruct_links(nodes)):
            for offset,target in zip((4,20,24),targets):
                struct.pack_into('<I',storage,i*32+offset,0 if target is None else base+target*32)
            if struct.unpack_from('<I',nodes[i],16)[0]:struct.pack_into('<I',storage,i*32+16,base+i*32)
        uc.mem_write(base,bytes(storage));uc.mem_write(result_addr,struct.pack('<i',-7))
        uc.mem_write(stack,struct.pack('<IIIII',stop,actor,base,0,result_addr))
        uc.reg_write(UC_X86_REG_ESP,stack);original_trace.clear()
        uc.emu_start(0x461460,stop,timeout=1_000_000,count=500_000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original flow exceeded bound')
        original_result=struct.unpack('<i',uc.mem_read(result_addr,4))[0]
        original_return=uc.reg_read(UC_X86_REG_EAX)
        native_trace=[]
        @callback
        def condition(context,index,truth):
            native_trace.append(('condition',index))
            right=struct.unpack_from('<f',nodes[index],12)[0]
            return native.messiah_scalar_condition(1,1.0,right,truth)
        @callback
        def action(context,index,value):
            native_trace.append(('action',index));value[0]=index+10;return 0
        budget=c.c_size_t(100000);value=c.c_int(-7);returned=c.c_size_t()
        status=native.messiah_program_run(packed,len(packed),links,0,0,c.byref(budget),None,
                                         condition,action,c.byref(value),c.byref(returned))
        return_address=0 if returned.value==c.c_size_t(-1).value else base+returned.value*32
        if status or native_trace!=original_trace or value.value!=original_result or return_address!=original_return:
            raise ValueError(f'Flow mismatch trial {trial}: status={status}, traces={native_trace==original_trace}, '
                             f'result={value.value}/{original_result}, return={return_address}/{original_return}')
        programs+=1;nodes_total+=len(nodes);events+=len(native_trace)
    return {'programs':programs,'nodes':nodes_total,'compared_trace_events':events,'result':'PASS',
            'scope':'Synthetic nested control flow with real scalar comparisons; engine operations stubbed, not gameplay.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
