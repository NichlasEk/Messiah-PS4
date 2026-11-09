"""Compare every native CMP event with the Python research reader."""
import argparse
import ctypes as c
import json
from pathlib import Path
from cmp import read_cmp, reconstruct_links


def compare(library, path):
    data=path.read_bytes();expected=[]
    result=read_cmp(data,event_visitor=lambda *event:expected.append(event))
    class Stats(c.Structure):
        _fields_=[('header',c.c_uint32*11),('programs',c.c_size_t),
                  ('commands',c.c_size_t),('operations',c.c_size_t)]
    visitor=c.CFUNCTYPE(c.c_int,c.c_void_p,c.c_uint,c.c_size_t,c.c_size_t,c.c_uint32)
    native=c.CDLL(str(library.resolve()))
    native.messiah_cmp_scan.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Stats),visitor,c.c_void_p]
    native.messiah_cmp_scan.restype=c.c_int
    actual=[]
    @visitor
    def collect(context,kind,offset,length,count):
        actual.append((kind,offset,length,count));return 0
    stats=Stats()
    if native.messiah_cmp_scan(data,len(data),c.byref(stats),collect,None):
        raise ValueError('Native CMP reader rejected file')
    if expected!=actual:raise ValueError('Native/Python CMP event mismatch')
    if list(stats.header)!=list(result['header']) or stats.commands!=result['command_nodes'] or stats.operations!=result['argument_nodes']:
        raise ValueError('Native/Python CMP statistics mismatch')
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
    native.messiah_cmp_load_program.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.POINTER(Program)]
    native.messiah_cmp_load_program.restype=c.c_int
    commands=[];operations=[];ordinal=0
    for kind,offset,length,count in expected:
        if kind==3:operations.append((offset,length))
        elif kind==2:commands.append((offset,length,len(operations)-count,count))
        else:
            p=Program()
            status=native.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p))
            if status not in (0,-2) or (p.command_count,p.operation_count)!=(len(commands),len(operations)):
                raise ValueError('Program capacity query mismatch')
            records=c.create_string_buffer(count*32)
            link_array=(Links*count)();command_array=(Command*count)();op_array=(Span*len(operations))()
            p.records=c.addressof(records);p.links=link_array;p.commands=command_array;p.operations=op_array
            p.command_capacity=count;p.operation_capacity=len(operations)
            if native.messiah_cmp_load_program(data,len(data),ordinal,c.byref(p)):
                raise ValueError('Native program load failed')
            nodes=[data[o:o+32] for o,_,_,_ in commands]
            if records.raw[:count*32]!=b''.join(nodes):raise ValueError('Command record mismatch')
            if [(x.serialized.offset,x.serialized.length,x.first_operation,x.operation_count) for x in command_array]!=commands:
                raise ValueError('Command operation mapping mismatch')
            if [(x.offset,x.length) for x in op_array]!=operations:raise ValueError('Operation span mismatch')
            if (p.serialized.offset,p.serialized.length)!=(offset,length):raise ValueError('Program span mismatch')
            sentinel=c.c_size_t(-1).value
            links=[tuple(None if v==sentinel else v for v in (x.next,x.field20,x.field24)) for x in link_array]
            if links!=reconstruct_links(nodes):raise ValueError('Program control-link mismatch')
            ordinal+=1;commands=[];operations=[]
    return {'programs':stats.programs,'commands':stats.commands,'operations':stats.operations,
            'identical_events':len(actual),'loaded_programs':ordinal,'bytes':len(data),'result':'PASS',
            'scope':'Exact spans, command arrays, operation mappings and links; no engine execution.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('library',type=Path);p.add_argument('file',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.library,a.file),indent=2))
