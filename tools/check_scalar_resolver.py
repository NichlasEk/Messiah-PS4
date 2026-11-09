"""Compare bounded native scalar resolution with the supplied x86 original."""
import argparse
import ctypes
import hashlib
import json
import math
from pathlib import Path
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW
    raw=executable.read_bytes();digest=hashlib.sha256(raw).hexdigest()
    if digest!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported original executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    arena=0x10000000;actor=arena;local=arena+4096;glob=arena+8192
    params=arena+12288;stack=arena+32768;stop=arena+61440;output=stop+256
    uc.mem_map(arena,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    # A private trampoline stores the original x87 result as double.
    uc.mem_write(stop,b'\xdd\x1d'+struct.pack('<I',output))
    uc.mem_write(actor+0x218,struct.pack('<I',local))
    uc.mem_write(0x5d25c8,struct.pack('<I',glob))
    kinds=[1,4,0,3,6,255,7,8]
    bits=[0x3fc00000,0x80000001,0x7fffffff,0x80000000,0xffffffff,0,16777217,42]
    local_bytes=b''.join(struct.pack('<HBBI',0,t,0,v) for t,v in zip(kinds,bits))
    global_bytes=b''.join(struct.pack('<HBBI',0,t,0,v) for t,v in zip(kinds,reversed(bits)))
    parameter_bytes=b''.join(struct.pack('<Hf',kind,value) for kind,value in
                            [(0,2.5),(1,2),(0x10,3),(0x80,4),(0x11,6),(0,-9),(1,0),(0x10,1)])
    uc.mem_write(local,local_bytes);uc.mem_write(glob,global_bytes);uc.mem_write(params,parameter_bytes)
    class Scope(ctypes.Structure):
        _fields_=[('locals',ctypes.c_void_p),('globals',ctypes.c_void_p),('parameters',ctypes.c_void_p),
                  ('local_count',ctypes.c_size_t),('global_count',ctypes.c_size_t),('parameter_count',ctypes.c_size_t)]
    local_buffer=ctypes.create_string_buffer(local_bytes)
    global_buffer=ctypes.create_string_buffer(global_bytes)
    parameter_buffer=ctypes.create_string_buffer(parameter_bytes)
    scope=Scope(ctypes.addressof(local_buffer),ctypes.addressof(global_buffer),None,8,8,8)
    native=ctypes.CDLL(str(library.resolve()))
    native.messiah_scalar_resolve.argtypes=[ctypes.POINTER(Scope),ctypes.c_uint8,ctypes.c_uint8,
                                           ctypes.c_float,ctypes.POINTER(ctypes.c_double)]
    native.messiah_scalar_resolve.restype=ctypes.c_int
    count=0
    for parameter_mode in (False,True):
        uc.mem_write(0x5ce328,struct.pack('<I',params if parameter_mode else 0))
        scope.parameters=ctypes.addressof(parameter_buffer) if parameter_mode else None
        for selector in (1,2,4,8):
            for flags in range(256):
                for index in range(8):
                    value=index+0.75
                    uc.mem_write(stack,struct.pack('<IIIfI',stop,actor,flags,value,selector))
                    uc.reg_write(UC_X86_REG_ESP,stack)
                    uc.emu_start(0x44d990,stop+6,timeout=100_000,count=2000)
                    if uc.reg_read(UC_X86_REG_EIP)!=stop+6:
                        raise ValueError('Original resolver exceeded execution bound')
                    expected=struct.unpack('<d',uc.mem_read(output,8))[0]
                    result=ctypes.c_double()
                    status=native.messiah_scalar_resolve(ctypes.byref(scope),flags,selector,value,ctypes.byref(result))
                    equal=(math.isnan(expected) and math.isnan(result.value)) or struct.pack('<d',expected)==struct.pack('<d',result.value)
                    if status or not equal:
                        raise ValueError(f'Mismatch params={parameter_mode} flags={flags} selector={selector} '
                                         f'value={value}: original={expected}, native={result.value}, status={status}')
                    count+=1
    return {'original_sha256':digest,'comparisons':count,'result':'PASS',
            'scope':'Valid scalar references and immediates; invalid references are bounded native errors, not emulated crashes.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library),indent=2))
