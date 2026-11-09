"""Compare original affine routines and initial real-3DX collision preparation."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from native_assets import NativeAssets,View,Mesh,Texture
from check_collision_polygons import Polygon


def compare(executable,library,root):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_FPCW
    raw=executable.read_bytes()
    if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':raise ValueError('Unsupported executable')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();uc=Uc(UC_ARCH_X86,UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;matrix_addr=base+64;output=base+128;stack=base+32768;stop=base+61440
    uc.mem_map(base,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
    native=NativeAssets(library).lib;vector=c.c_float*3;matrix_type=c.c_float*12
    native.messiah_collision_transform.argtypes=[c.POINTER(c.c_float),c.POINTER(c.c_float),c.c_int,c.POINTER(c.c_float)]
    native.messiah_3dx_collision_polygon.argtypes=[c.POINTER(View),c.c_uint32,c.c_uint16,c.POINTER(Polygon)]
    native.messiah_3dx_collision_prepare.argtypes=native.messiah_3dx_collision_polygon.argtypes
    def original(v,m,point):
        uc.mem_write(base,bytes(v));uc.mem_write(matrix_addr,bytes(m))
        uc.mem_write(stack,struct.pack('<4I',stop,base,output,matrix_addr));uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x467080 if point else 0x467020,stop,timeout=100_000,count=1000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:raise ValueError('Original exceeded bound')
        return bytes(uc.mem_read(output,12))
    rng=random.Random(467080);comparisons=0
    for _ in range(2000):
        v=vector(*(rng.uniform(-1e6,1e6) for _ in range(3)))
        m=matrix_type(*(rng.uniform(-10,10) for _ in range(12)))
        for point in (0,1):
            result=vector()
            if native.messiah_collision_transform(v,m,point,result) or bytes(result)!=original(v,m,point):raise ValueError('Transform mismatch')
            comparisons+=1
    totals=dict(files=0,translation_objects=0,matrix_objects=0,prepared_polygons=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0]
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):raise ValueError('Native open failed')
        for i,mesh in enumerate(meshes):
            o=mesh.object_offset;flags=struct.unpack_from('<I',data,o+204)[0]
            totals['translation_objects' if flags&0x200000 else 'matrix_objects']+=1
            if not mesh.triangles+mesh.quads:continue
            # First and last polygon per object exercise both ends/primitive types.
            for leaf in sorted({0,mesh.triangles+mesh.quads-1}):
                local=Polygon();prepared=Polygon()
                if native.messiah_3dx_collision_polygon(c.byref(view),i,leaf,c.byref(local)) or native.messiah_3dx_collision_prepare(c.byref(view),i,leaf,c.byref(prepared)):raise ValueError('Preparation failed')
                if (local.corners,list(local.indices),local.material)!=(prepared.corners,list(prepared.indices),prepared.material):raise ValueError('Metadata changed')
                if flags&0x200000:
                    translation=struct.unpack_from('<3f',data,o+16)
                    expected=[struct.pack('<3f',*(float(v[j])+translation[j] for j in range(3))) for v in local.vertices[:local.corners]]
                    normal=bytes(local.normal)
                else:
                    m=matrix_type(*struct.unpack_from('<12f',data,o+48))
                    expected=[original(v,m,1) for v in local.vertices[:local.corners]];normal=original(local.normal,m,0)
                if [bytes(v) for v in prepared.vertices[:prepared.corners]]!=expected or bytes(prepared.normal)!=normal:raise ValueError(f'Real preparation mismatch {path.name}/{i}/{leaf}')
                totals['prepared_polygons']+=1
        totals['files']+=1
    return dict(result='PASS',synthetic_original_comparisons=comparisons,**totals,
        scope='Original vector/point routines and first/last real polygon per object. Translation-only path compared to exact float addition; initial poses only, not moving actor/world simulation.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path);p.add_argument('library',type=Path);p.add_argument('root',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library,a.root),indent=2))
