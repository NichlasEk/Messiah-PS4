"""Compare native sphere-tree candidate order with original 0x428ca0."""
import argparse
import ctypes as c
import hashlib
import json
from pathlib import Path
import random
import struct


def compare(executable, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX, UC_X86_REG_FPCW
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
        raise ValueError('Unsupported executable')
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    uc.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base = 0x10000000
    stack, output, stop = base+32768, base+16384, base+61440
    uc.mem_map(base, 65536)
    uc.reg_write(UC_X86_REG_FPCW, 0x37f)
    class Node(c.Structure):
        _fields_ = [('center', c.c_float*3), ('radius', c.c_float),
                    ('left', c.c_size_t), ('right', c.c_size_t), ('leaf', c.c_uint16)]
    native = c.CDLL(str(library.resolve()))
    native.messiah_collision_candidates.argtypes = [c.POINTER(Node), c.c_size_t, c.c_size_t,
        c.POINTER(c.c_float), c.c_float, c.POINTER(c.c_uint16), c.c_size_t,
        c.POINTER(c.c_size_t), c.c_size_t, c.c_size_t, c.POINTER(c.c_size_t)]
    rng = random.Random(428)
    cases = []
    # Exact tangency and adjacent float coordinates, coincident zero-radius
    # spheres, extreme radii, negative positions, and nonzero query radii.
    for x in (0., 1., -1., 2., -2., 1.9999998807907104, 2.000000238418579, 2**-149, 3e38):
        for radius in (0., 1., 2**-149, 3e38):
            cases.append(([((0,0,0),1.,None,65535)], (x,0,0), radius))
    for _ in range(1000):
        depth = rng.randrange(0, 6)
        size = 2**(depth+1)-1
        nodes = []
        for i in range(size):
            children = (2*i+1,2*i+2) if 2*i+1<size else None
            # Large internal bounds ensure both traversal and culling coverage.
            radius = rng.uniform(5,40) if children else rng.uniform(0,10)
            nodes.append((tuple(rng.uniform(-10,10) for _ in range(3)),radius,children,rng.randrange(65536)))
        cases.append((nodes,tuple(rng.uniform(-20,20) for _ in range(3)),rng.uniform(0,15)))
    total_candidates = 0
    for source, center, radius in cases:
        nodes = (Node*len(source))()
        for i,(position,r,children,leaf) in enumerate(source):
            nodes[i].center[:] = position
            nodes[i].radius = r
            nodes[i].left, nodes[i].right = children if children else (c.c_size_t(-1).value,0)
            nodes[i].leaf = leaf
            packed = struct.pack('<4fII', *nodes[i].center, nodes[i].radius,
                base+children[0]*24 if children else 0, base+children[1]*24 if children else leaf)
            uc.mem_write(base+i*24,packed)
        query = (c.c_float*3)(*center)
        radius = c.c_float(radius).value
        uc.mem_write(0x5b1920,struct.pack('<4f',radius,*query))
        uc.mem_write(output,b'\xa5'*512)
        uc.mem_write(stack,struct.pack('<IIII',stop,base,output,0))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x428ca0,stop,timeout=100_000,count=20000)
        if uc.reg_read(UC_X86_REG_EIP)!=stop:
            raise ValueError('Original traversal exceeded bound')
        expected_count = uc.reg_read(UC_X86_REG_EAX)
        if expected_count>len(nodes):
            raise ValueError('Invalid original result count')
        expected = bytes(uc.mem_read(output,expected_count*2))
        result = (c.c_uint16*len(nodes))()
        workspace = (c.c_size_t*len(nodes))()
        count = c.c_size_t()
        status = native.messiah_collision_candidates(nodes,len(nodes),0,query,radius,
            result,len(result),workspace,len(workspace),len(nodes),c.byref(count))
        if status or count.value!=expected_count or bytes(result)[:count.value*2]!=expected:
            raise ValueError(f'Candidate mismatch: count={count.value}, expected={expected_count}, status={status}')
        total_candidates += count.value
    return {'result':'PASS','queries':len(cases),'matched_candidates':total_candidates,
        'scope':'Synthetic sphere trees, exact candidate IDs/order. No polygon intersection or real scene collision proof.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('executable',type=Path)
    p.add_argument('library',type=Path)
    a=p.parse_args()
    print(json.dumps(compare(a.executable,a.library),indent=2))
