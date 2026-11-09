"""Compare original object-local sphere conversion on every original object."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct
from native_assets import NativeAssets, Mesh, Texture, View


def compare(executable, library, root):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe = pefile.PE(data=raw); image = pe.get_memory_mapped_image()
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base, stack, query = 0x10000000, 0x10008000, 0x10001000
    uc.mem_map(base,65536); uc.reg_write(UC_X86_REG_FPCW,0x37f)
    native = NativeAssets(library).lib
    vector = c.c_float*3
    fn = native.messiah_3dx_collision_local_sphere
    fn.argtypes = [c.POINTER(View),c.c_uint32,c.POINTER(c.c_float),c.c_float,
                   c.POINTER(c.c_float),c.POINTER(c.c_float)]
    rng = random.Random(0x428e38)
    totals = dict(files=0,objects=0,queries=0,translation_objects=0,matrix_objects=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower() != '.3dx': continue
        data = path.read_bytes()
        nm = struct.unpack_from('<H',data,2)[0]; nt = struct.unpack_from('<H',data,16)[0]
        meshes, textures = (Mesh*nm)(), (Texture*nt)()
        source, view = c.create_string_buffer(data), View()
        if native.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt):
            raise ValueError('Open failed')
        totals['files'] += 1
        for i, mesh in enumerate(meshes):
            obj = data[mesh.object_offset:mesh.object_offset+248]
            uc.mem_write(base,obj)
            totals['objects'] += 1
            totals['translation_objects' if struct.unpack_from('<I',obj,204)[0]&0x200000 else 'matrix_objects'] += 1
            pos = struct.unpack_from('<3f',obj,16)
            for center, radius in [(pos,0),(tuple(p+rng.uniform(-1000,1000) for p in pos),rng.uniform(0,100))]:
                world = vector(*center); out = vector(); r = c.c_float()
                uc.mem_write(query+0x4c,bytes(world)+struct.pack('<f',radius))
                uc.mem_write(stack+0xcc,struct.pack('<I',base))
                uc.mem_write(stack+0x100,struct.pack('<I',query))
                uc.reg_write(UC_X86_REG_ESP,stack)
                # Executes both branches and real 0x4204b0 call, no substituted math.
                uc.emu_start(0x428e38,0x428f19,timeout=1_000_000,count=200)
                if uc.reg_read(UC_X86_REG_EIP) != 0x428f19: raise ValueError('Execution bound')
                if fn(c.byref(view),i,world,radius,out,c.byref(r)): raise ValueError('Native rejected case')
                expected = bytes(uc.mem_read(0x5b1924,12))+bytes(uc.mem_read(0x5b1920,4))
                if bytes(out)+bytes(r) != expected: raise ValueError(f'Mismatch {path.name}/{i}')
                totals['queries'] += 1
    return dict(result='PASS',**totals,scope='Original world-to-object sphere block with initial serialized poses. No runtime pose update or complete collision response.')


if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path);p.add_argument('library',type=Path);p.add_argument('root',type=Path)
    a=p.parse_args();print(json.dumps(compare(a.executable,a.library,a.root),indent=2))
