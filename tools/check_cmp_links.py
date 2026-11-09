"""Compare reconstructed links with the local original x86 loader in Unicorn.

Requires optional pefile/unicorn packages. Executes only the bounded link-building
routine in an isolated emulator, never the Windows application or imported APIs.
No original code/data is included in this tool or its summary output.
"""
import argparse
import ctypes
import hashlib
import json
from pathlib import Path
import struct

from cmp import read_cmp, reconstruct_links


def compare(executable, compiled, native_library=None):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EIP

    raw=executable.read_bytes()
    digest=hashlib.sha256(raw).hexdigest()
    if digest!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable; routine addresses must be verified first')
    pe=pefile.PE(data=raw)
    image=pe.get_memory_mapped_image();base=pe.OPTIONAL_HEADER.ImageBase
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(base,(len(image)+4095)&~4095);uc.mem_write(base,image)
    nodes_base=0x10000000;capacity=16*1024*1024;stack=0x20000000
    uc.mem_map(nodes_base,capacity);uc.mem_map(stack,65536)
    totals={'programs':0,'nodes':0,'compared_links':0}
    class NativeLinks(ctypes.Structure):
        _fields_=[('next',ctypes.c_size_t),('field20',ctypes.c_size_t),('field24',ctypes.c_size_t)]
    native=None
    if native_library:
        native=ctypes.CDLL(str(native_library.resolve()))
        native.messiah_program_links.argtypes=[ctypes.c_void_p,ctypes.c_size_t,
                                               ctypes.POINTER(NativeLinks),ctypes.c_size_t]
        native.messiah_program_links.restype=ctypes.c_int

    def visit(offset,nodes):
        totals['programs']+=1
        if not nodes:return
        if len(nodes)*32>capacity:raise ValueError('Oracle node capacity exceeded')
        packed=b''.join(nodes);storage=bytearray(packed)
        expected_links=reconstruct_links(nodes)
        if native:
            output=(NativeLinks*len(nodes))()
            if native.messiah_program_links(packed,len(packed),output,len(nodes))!=0:
                raise ValueError('Native link reconstruction rejected program')
            sentinel=ctypes.c_size_t(-1).value
            for expected,actual_links in zip(expected_links,output):
                actual_tuple=tuple(None if x==sentinel else x for x in
                                   (actual_links.next,actual_links.field20,actual_links.field24))
                if actual_tuple!=expected:raise ValueError('Native/Python link mismatch')
        for i,node in enumerate(nodes):
            if struct.unpack_from('<II',node,20)!=(0,0):
                raise ValueError('Nonzero serialized structural links need investigation')
            struct.pack_into('<I',storage,i*32+4,nodes_base+(i+1)*32)
        uc.mem_write(nodes_base,bytes(storage))
        uc.reg_write(UC_X86_REG_EBP,nodes_base)
        uc.reg_write(UC_X86_REG_ESI,len(nodes))
        uc.reg_write(UC_X86_REG_ESP,stack+32768)
        uc.emu_start(0x4b3b49,0x4b3c18,timeout=5_000_000,count=50_000_000)
        if uc.reg_read(UC_X86_REG_EIP)!=0x4b3c18:
            raise ValueError(f'Original link routine exceeded bounded run at CMP {offset}')
        actual=uc.mem_read(nodes_base,len(storage))
        for i,expected in enumerate(expected_links):
            for field,target in zip((4,20,24),expected):
                address=struct.unpack_from('<I',actual,i*32+field)[0]
                wanted=0 if target is None else nodes_base+target*32
                if address!=wanted:
                    raise ValueError(f'Link mismatch: program {offset}, node {i}, field {field}')
                totals['compared_links']+=1
        totals['nodes']+=len(nodes)

    read_cmp(compiled.read_bytes(),visit)
    return {'original_sha256':digest,**totals,'result':'PASS','native_compared':bool(native),
            'scope':'Structural link reconstruction only; no script execution or gameplay.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('compiled',type=Path)
    p.add_argument('--native-library',type=Path)
    a=p.parse_args()
    print(json.dumps(compare(a.executable,a.compiled,a.native_library),indent=2))
