"""Validate native CMP sound table and inventory name coverage in local archives."""
import argparse
import ctypes as c
import json
import struct
from pathlib import Path

class Span(c.Structure):
    _fields_=[('offset',c.c_size_t),('length',c.c_size_t)]

def check(app,library):
    data=(app/'Messiah.cmp').read_bytes();blob=c.create_string_buffer(data)
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_cmp_sounds
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Span),c.POINTER(c.c_size_t)]
    span,count=Span(),c.c_size_t()
    assert not fn(blob,len(data),c.byref(span),c.byref(count))
    assert count.value==struct.unpack_from('<I',data)[0]
    assert span.length==count.value*264 and span.offset==44
    records=data[span.offset:span.offset+span.length]
    archives={}
    for stem in ('seffx','espeek'):
        index=(app/'pc/sound'/f'{stem}.idx').read_bytes()
        archives[stem]={index[i:i+120].split(b'\0')[0].replace(b'/',b'\\').upper() for i in range(0,len(index),128)}
    nonempty=empty=resolved=0;missing=[];multiple=0
    for index in range(count.value):
        record=records[index*264:(index+1)*264]
        name=record[:120].split(b'\0')[0]
        if not name:empty+=1;continue
        nonempty+=1
        assert struct.unpack_from('<I',record,140)[0]==index
        multiple+=record[124]>1
        if any(name.upper() in names for names in archives.values()):resolved+=1
        else:missing.append(index)
    return {'result':'PASS','records':count.value,'empty_slots':empty,
            'nonempty_records':nonempty,'archive_resolved':resolved,
            'missing_archive_ids':missing,'field124_gt1':multiple,
            'scope':'Original4b2ebb table layout and48a652 ID stride; all nonempty stored IDs match ordinal. Selection/chaining/scheduling remains unimplemented.'}

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('app',type=Path);parser.add_argument('library',type=Path)
    args=parser.parse_args();print(json.dumps(check(args.app,args.library),indent=2))
