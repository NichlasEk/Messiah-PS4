"""Execute an eligible original CMP program with its own local variable table.

Only scalar, no-global-reference programs are accepted by this bounded probe.
No source scripts or derived executable data are emitted.
"""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import struct
from check_scalar_runtime import Program, Links, Command, Span, Scope, Report

class Info(c.Structure):
    _fields_=[('owner_offset',c.c_size_t),('variable_offset',c.c_size_t),
              ('variable_count',c.c_uint32),('owner_kind',c.c_uint32),('owner_index',c.c_uint32)]


def compare(executable,compiled,library,ordinal):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_EAX
    raw=executable.read_bytes();digest=hashlib.sha256(raw).hexdigest()
    if digest!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    data=compiled.read_bytes();native=c.CDLL(str(library.resolve()))
    native.messiah_cmp_program_info.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Info)]
    native.messiah_cmp_load_program.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Program)]
    native.messiah_run_scalar.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Program),c.POINTER(Scope),c.POINTER(c.c_size_t),c.POINTER(Report)]
    info=Info();p=Program()
    if native.messiah_cmp_program_info(data,len(data),ordinal,c.byref(info)) or info.owner_kind!=5:
        raise ValueError('Probe requires an owned header-5 local scope')
    if native.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p)) not in (0,-2):raise ValueError('Query failed')
    if not p.command_count or p.command_count>1024 or p.operation_count>1024 or info.variable_count>1024:
        raise ValueError('Probe capacity exceeded or empty program')
    records=c.create_string_buffer(p.command_count*32);links=(Links*p.command_count)()
    commands=(Command*p.command_count)();operations=(Span*p.operation_count)()
    p.records=c.addressof(records);p.links=links;p.commands=commands;p.operations=operations
    p.command_capacity=p.command_count;p.operation_capacity=p.operation_count
    if native.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p)):raise ValueError('Load failed')
    variables=data[info.variable_offset:info.variable_offset+info.variable_count*8]
    if any(variables[i+2] in (2,5) for i in range(0,len(variables),8)):raise ValueError('Nonscalar scope unsupported')
    locals_buffer=c.create_string_buffer(variables);scope=Scope(c.addressof(locals_buffer),None,None,info.variable_count,0,0)
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;ops=base+0x10000;actor=base+0x20000;local=actor+4096
    result=actor+16384;stack=base+0x60000;stop=base+0x7f000
    uc.mem_map(base,0x80000);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    uc.mem_write(actor+0x218,struct.pack('<I',local));uc.mem_write(local,variables)
    stored=bytearray(records.raw);op_storage=bytearray()
    for i,span in enumerate(operations):
        op=bytearray(data[span.offset:span.offset+32])
        if op[0]!=17 or op[1]&0xf0 or struct.unpack_from('<H',op,10)[0] not in (8,10,11,12,13):
            raise ValueError('Probe requires implemented local scalar operations')
        struct.pack_into('<I',op,28,0);op_storage+=op
    sentinel=c.c_size_t(-1).value
    for i,command in enumerate(commands):
        if stored[i*32+10]&0xf0:raise ValueError('Global/string command operand unsupported in this probe')
        for field,target in zip((4,20,24),(links[i].next,links[i].field20,links[i].field24)):
            struct.pack_into('<I',stored,i*32+field,0 if target==sentinel else base+target*32)
        struct.pack_into('<I',stored,i*32+16,ops+command.first_operation*32 if command.operation_count else 0)
        for j in range(command.operation_count):
            index=command.first_operation+j
            struct.pack_into('<I',op_storage,index*32+28,ops+(index+1)*32 if j+1<command.operation_count else 0)
    uc.mem_write(base,bytes(stored));uc.mem_write(ops,bytes(op_storage))
    total_operations=total_conditions=0
    for invocation in range(100):
        uc.mem_write(result,struct.pack('<i',1));uc.mem_write(stack,struct.pack('<IIIII',stop,actor,base,0,result))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x461460,stop,timeout=1_000_000,count=100000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded execution bound')
        budget=c.c_size_t(10000);report=Report()
        status=native.messiah_run_scalar(data,len(data),c.byref(p),c.byref(scope),c.byref(budget),c.byref(report))
        if status:raise ValueError(f'Native stopped: stage={report.failure}, command={report.fault_command}, operation={report.fault_operation}')
        if locals_buffer.raw[:len(variables)]!=uc.mem_read(local,len(variables)):raise ValueError('Variable-state mismatch')
        original_return=uc.reg_read(UC_X86_REG_EAX)
        returned=0 if report.returned==sentinel else base+report.returned*32
        if returned!=original_return or report.value!=struct.unpack('<i',uc.mem_read(result,4))[0]:raise ValueError('Return-state mismatch')
        total_operations+=report.operations;total_conditions+=report.conditions
    return {'program_ordinal':ordinal,'owner_kind':info.owner_kind,'owner_index':info.owner_index,
            'local_variables':info.variable_count,'invocations':100,'operations':total_operations,
            'conditions':total_conditions,'result':'PASS','original_sha256':digest,
            'initial_scope_sha256':hashlib.sha256(variables).hexdigest(),
            'final_scope_sha256':hashlib.sha256(locals_buffer.raw[:len(variables)]).hexdigest(),
            'scope':'Original scalar CMP program and original locals; repeated invocations are not game frames or gameplay proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('compiled',type=Path)
    p.add_argument('library',type=Path);p.add_argument('--ordinal',type=int,default=266)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.compiled,a.library,a.ordinal),indent=2))
