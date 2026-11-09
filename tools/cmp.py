"""Bounded structural CMP reader following the supplied executable's loader.

No execution, pointer relocation or opcode semantics are implemented.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct


def read_cmp(data):
    cursor=0; sections=[]; commands=Counter(); arguments=Counter(); node_count=0; argument_count=0
    def take(size):
        nonlocal cursor
        if size<0 or size>len(data)-cursor:raise ValueError(f'CMP block outside file at {cursor}: {size}')
        start=cursor;cursor+=size;return data[start:cursor]
    def u32(p,offset=0):return struct.unpack_from('<I',p,offset)[0]
    def u16(p,offset=0):return struct.unpack_from('<H',p,offset)[0]
    def mark(name,start,count):sections.append({'section':name,'offset':start,'size':cursor-start,'count':count})
    def variables(count):
        raw=take(count*8)
        for i in range(count):
            if raw[i*8+2] in (2,5):take(12)
    def program(count):
        nonlocal node_count,argument_count
        if count>(len(data)-cursor)//32:raise ValueError('CMP command count outside remaining data')
        for _ in range(count):
            node=take(32);node_count+=1;commands[u16(node,8)]+=1
            if node[10]&0x88==0x88:take(u32(node,12))
            nargs=u32(node,16)
            if nargs>(len(data)-cursor)//32:raise ValueError('CMP argument count outside remaining data')
            for _ in range(nargs):
                arg=take(32);argument_count+=1;arguments[arg[0]]+=1
                if arg[1]==255:
                    take(u32(arg,12));take(u32(arg,4))
                elif arg[1]&0x88==0x88:take(u32(arg,12))
                if arg[0]==32:take(u32(arg,16)*6)
                elif (arg[0]==18 and u16(arg,10)==8) or (arg[0] in (27,78) and arg[1]==0):take(24)
    header=struct.unpack('<11I',take(44))
    for index,stride in [(0,264),(1,516),(2,103)]:
        start=cursor;take(header[index]*stride);mark(f'header_{index}_records',start,header[index])
    start=cursor
    for _ in range(header[3]):
        record=take(542);take(u32(record))
    mark('header_3_records',start,header[3])
    start=cursor
    for _ in range(header[4]):
        record=take(52)
        if u32(record,44):take(36)
        count=u32(record,32)
        if count>(len(data)-cursor)//28:raise ValueError('CMP child count outside data')
        for _ in range(count):child=take(28);take(u32(child))
        take(u32(record,40)*2)
    mark('header_4_records',start,header[4])
    start=cursor
    for _ in range(header[5]):
        record=take(28);variables(u16(record,14));program(u32(record,20))
    mark('header_5_programs',start,header[5])
    start=cursor
    for _ in range(header[6]):
        record=take(28)
        if u32(record):program(u32(record,12))
    mark('header_6_programs',start,header[6])
    start=cursor
    record=take(28);variables(u32(record,4));program(u32(record,12))
    mark('global_program',start,1)
    start=cursor;take(header[7]*256);mark('header_7_records',start,header[7])
    start=cursor;take(header[8]);mark('header_8_blob',start,1)
    start=cursor
    for _ in range(header[9]):record=take(8);take(u32(record))
    mark('header_9_chunks',start,header[9])
    start=cursor;take(header[10]);mark('header_10_blob',start,1)
    if cursor!=len(data):raise ValueError(f'unconsumed CMP tail: {len(data)-cursor}')
    return {'header':header,'sections':sections,'end':cursor,'command_nodes':node_count,
            'argument_nodes':argument_count,'command_word_at_8':dict(sorted(commands.items())),
            'argument_byte_at_0':dict(sorted(arguments.items())),
            'limitation':'Structural only; numeric fields are not yet mapped to executable semantics.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('file',type=Path);a=p.parse_args()
    print(json.dumps(read_cmp(a.file.read_bytes()),indent=2))
