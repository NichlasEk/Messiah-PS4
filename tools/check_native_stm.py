#!/usr/bin/env python3
"""Compare every native decoded STM frame with the Python reference; metadata only."""
import argparse
import ctypes as C
import json
from pathlib import Path
from stm import Stm


class View(C.Structure):
    _fields_ = [('data', C.c_void_p), ('size', C.c_size_t)] + [
        (name, C.c_uint32) for name in ('frames','width','height','stream_offset','palette_offset')]


def check(library, directory):
    lib=C.CDLL(str(library.resolve()))
    lib.messiah_stm_open.argtypes=[C.POINTER(View),C.c_void_p,C.c_size_t]
    lib.messiah_stm_open.restype=C.c_int
    lib.messiah_stm_frame.argtypes=[C.POINTER(View),C.c_uint32,C.c_void_p,C.c_size_t]
    lib.messiah_stm_frame.restype=C.c_int
    paths=sorted(p for p in directory.iterdir() if p.suffix.casefold()=='.stm')
    if not paths:raise ValueError('no STM files')
    rows=[]
    for path in paths:
        raw=path.read_bytes();source=C.create_string_buffer(raw);view=View()
        reference=Stm(raw)
        if lib.messiah_stm_open(C.byref(view),source,len(raw)):
            raise ValueError(f'native rejected {path.name}')
        if (view.frames,view.width,view.height)!=(reference.count,reference.width,reference.height):
            raise ValueError(f'header mismatch: {path.name}')
        output=C.create_string_buffer(view.width*view.height)
        for frame in range(view.frames):
            if lib.messiah_stm_frame(C.byref(view),frame,output,len(output)) or output.raw != reference.frame(frame):
                raise ValueError(f'pixel mismatch: {path.name} frame {frame}')
        rows.append({'file':path.name,'frames':view.frames,'identical':True})
    return {'files':len(rows),'frames':sum(r['frames'] for r in rows),'results':rows}


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('library',type=Path)
    parser.add_argument('directory',type=Path)
    args=parser.parse_args()
    print(json.dumps(check(args.library,args.directory),indent=2))
