"""Whole scalar program oracle: original traversal and real operation handlers."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from cmp import reconstruct_links

class Span(c.Structure):
    _fields_=[('offset',c.c_size_t),('length',c.c_size_t)]
class Links(c.Structure):
    _fields_=[('next',c.c_size_t),('field20',c.c_size_t),('field24',c.c_size_t)]
class Command(c.Structure):
    _fields_=[('serialized',Span),('first_operation',c.c_size_t),('operation_count',c.c_size_t)]
class Program(c.Structure):
    _fields_=[('records',c.c_void_p),('links',c.POINTER(Links)),('commands',c.POINTER(Command)),
              ('operations',c.POINTER(Span)),('command_capacity',c.c_size_t),('operation_capacity',c.c_size_t),
              ('command_count',c.c_size_t),('operation_count',c.c_size_t),('serialized',Span)]
class Scope(c.Structure):
    _fields_=[('locals',c.c_void_p),('globals',c.c_void_p),('parameters',c.c_void_p),
              ('local_count',c.c_size_t),('global_count',c.c_size_t),('parameter_count',c.c_size_t)]
class Report(c.Structure):
    _fields_=[('conditions',c.c_size_t),('operations',c.c_size_t),('fault_command',c.c_size_t),
              ('fault_operation',c.c_size_t),('value',c.c_int),('failure',c.c_int),('returned',c.c_size_t)]


def compare(executable,library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_EAX
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;ops=base+4096;actor=base+8192;local=base+12288;glob=base+16384
    result=glob+256;stack=base+0x30000;stop=base+0x3f000
    uc.mem_map(base,0x40000);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    native=c.CDLL(str(library.resolve()))
    native.messiah_cmp_load_program.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Program)]
    native.messiah_run_scalar.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Program),c.POINTER(Scope),
                                       c.POINTER(c.c_size_t),c.POINTER(Report)]
    cases=0
    for predicate in (1,2,3,4,5,6,7,8,9,35):
        for comparison in (-2147483648.0,-1.0,0.0,1.0,2.0,6.0):
            for code in (8,10,11,12,13):
                nodes=[bytearray(32) for _ in range(3)];operations=[bytearray(32) for _ in range(2)]
                nodes[0][1]=1;nodes[0][2]=predicate;nodes[0][10]=0x10
                struct.pack_into('<f',nodes[0],12,comparison)
                for n in nodes:n[3]=255
                nodes[1][0]=1
                for n in nodes[1:]:struct.pack_into('<I',n,16,1)
                for operation,subcode,source in zip(operations,(8,code),(2.0,3.0)):
                    operation[0]=17;struct.pack_into('<H',operation,10,subcode);struct.pack_into('<f',operation,4,source)
                header=bytearray(72);struct.pack_into('<I',header,56,3)
                data=bytes(header+nodes[0]+nodes[1]+operations[0]+nodes[2]+operations[1])
                records=c.create_string_buffer(96);links=(Links*3)();commands=(Command*3)();spans=(Span*2)()
                p=Program(c.addressof(records),links,commands,spans,3,2)
                if native.messiah_cmp_load_program(data,len(data),0,c.byref(p)):raise ValueError('Native load failed')
                stored=bytearray(b''.join(nodes))
                for i,targets in enumerate(reconstruct_links(nodes)):
                    for field,target in zip((4,20,24),targets):
                        struct.pack_into('<I',stored,i*32+field,0 if target is None else base+target*32)
                    if i:struct.pack_into('<I',stored,i*32+16,ops+(i-1)*32)
                uc.mem_write(base,bytes(stored));uc.mem_write(ops,b''.join(operations))
                local_bytes=struct.pack('<HBBf',0,1,0,4.0);global_bytes=struct.pack('<HBBf',0,1,0,-2147483648.0 if comparison==-2147483648.0 else 1.0)
                local_buffer=c.create_string_buffer(local_bytes);global_buffer=c.create_string_buffer(global_bytes)
                scope=Scope(c.addressof(local_buffer),c.addressof(global_buffer),None,1,1,0)
                uc.mem_write(local,local_bytes);uc.mem_write(glob,global_bytes);uc.mem_write(result,struct.pack('<i',1))
                uc.mem_write(stack,struct.pack('<IIIII',stop,actor,base,0,result))
                uc.reg_write(UC_X86_REG_ESP,stack)
                uc.emu_start(0x461460,stop,timeout=1_000_000,count=100000)
                if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original execution bound exceeded')
                budget=c.c_size_t(1000);report=Report()
                status=native.messiah_run_scalar(data,len(data),c.byref(p),c.byref(scope),c.byref(budget),c.byref(report))
                if status or local_buffer.raw[:8]!=uc.mem_read(local,8) or global_buffer.raw[:8]!=uc.mem_read(glob,8):
                    raise ValueError(f'Runtime mismatch predicate={predicate},comparison={comparison},code={code}')
                if report.value!=struct.unpack('<i',uc.mem_read(result,4))[0] or uc.reg_read(UC_X86_REG_EAX)!=0 or report.returned!=c.c_size_t(-1).value:
                    raise ValueError('Runtime return mismatch')
                cases+=1
    return {'programs':cases,'result':'PASS','engine_stubs':0,
            'scope':'Synthetic serialized scalar programs, original real traversal/comparisons/arithmetic; not game-script coverage.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
