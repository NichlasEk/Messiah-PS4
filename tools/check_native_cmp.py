"""Compare every native CMP event with the Python research reader."""
import argparse
import ctypes as c
import json
from pathlib import Path
from cmp import read_cmp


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
    return {'programs':stats.programs,'commands':stats.commands,'operations':stats.operations,
            'identical_events':len(actual),'bytes':len(data),'result':'PASS',
            'scope':'Exact serialized spans/counts; no relocation or script execution.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('library',type=Path);p.add_argument('file',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.library,a.file),indent=2))
