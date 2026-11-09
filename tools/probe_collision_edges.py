"""Execute original edge/vertex collision routine and capture its state contract.

This is an original-runtime probe, not a native implementation comparison.
Only aggregate and synthetic-case evidence is emitted; executable stays local.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct


class OriginalEdges:
    def __init__(self, executable):
        import pefile
        from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
        from unicorn.x86_const import UC_X86_REG_FPCW
        raw=executable.read_bytes()
        if hashlib.sha256(raw).hexdigest()!='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1':
            raise ValueError('Unsupported executable')
        pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
        self.uc=uc=Uc(UC_ARCH_X86,UC_MODE_32)
        uc.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095)
        uc.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
        uc.mem_map(0x10000000,65536);uc.reg_write(UC_X86_REG_FPCW,0x37f)
        self.branches=[]
        self.vertex_only=False
        def trace(uc,address,size,user):
            self.branches.append('vertex' if address==0x4285de else 'edge')
        uc.hook_add(UC_HOOK_CODE,trace,begin=0x4285de,end=0x4285de)
        uc.hook_add(UC_HOOK_CODE,trace,begin=0x428aa9,end=0x428aa9)

        def vertex_stop(uc,address,size,user):
            if self.vertex_only:uc.emu_stop()
        uc.hook_add(UC_HOOK_CODE,vertex_stop,begin=0x4286c3,end=0x4286c3)

    def run(self,start,end,radius,upper=1,lower=0,special=False,global_scale=None,vertex_only=False,vertex=(0,0,0),polygon=None,polygon_normal=(0,0,-1)):
        from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
        uc=self.uc;self.branches=[];self.vertex_only=vertex_only
        base=0x10000000;obj=base+4096;meta=obj+256;verts=base+8192
        normal=verts+128;stack=base+32768;stop=base+61440
        delta=[end[i]-start[i] for i in range(3)]
        scale=sum(x*x for x in delta)**.5
        direction=[x/scale if scale else 0 for x in delta]
        query=bytearray(256)
        struct.pack_into('<ffI',query,4,upper,lower,9)
        for offset,v in ((0x14,start),(0x20,end),(0x2c,direction),(0x4c,[(start[i]+end[i])/2 for i in range(3)])):
            struct.pack_into('<3f',query,offset,*v)
        struct.pack_into('<f',query,0x38,scale);struct.pack_into('<f',query,0x48,radius)
        struct.pack_into('<f',query,0x58,scale/2+radius)
        struct.pack_into('<3f',query,0x64,7,8,9)
        metadata=struct.pack('<4H',0,1,2,65535 if polygon is not None and len(polygon)==3 else 3)+bytes(60)
        uc.mem_write(base,bytes(query));uc.mem_write(obj,bytes(248))
        uc.mem_write(obj+0xe4,struct.pack('<I',int(special)))
        uc.mem_write(meta,metadata)
        points=polygon if polygon is not None else [tuple(v[i]+vertex[i] for i in range(3)) for v in ((0,0,0),(2,0,0),(2,2,0),(0,2,0))]
        points=list(points)+[(0,0,0)]*(4-len(points))
        uc.mem_write(verts,struct.pack('<12f',*(x for v in points for x in v)))
        uc.mem_write(normal,struct.pack('<3f',*polygon_normal))
        globals_before=bytes([0xa5])*96;uc.mem_write(0x5b67ec,globals_before)
        uc.mem_write(0x5b1968,struct.pack('<f',scale if global_scale is None else global_scale))
        uc.mem_write(stack,struct.pack('<9I',stop,base,obj,meta,verts,verts+12,verts+24,verts+36,normal))
        uc.reg_write(UC_X86_REG_ESP,stack)
        uc.emu_start(0x428260,stop,timeout=1_000_000,count=20000)
        if uc.reg_read(UC_X86_REG_EIP)!=(0x4286c3 if vertex_only else stop):raise ValueError('Original exceeded bound')
        after=bytes(uc.mem_read(base,256));g=bytes(uc.mem_read(0x5b67ec,96))
        self.query_after=after;self.globals_after=g
        return dict(hit=int(bool(self.branches)) if vertex_only else uc.reg_read(UC_X86_REG_EAX),fraction=struct.unpack_from('<f',after,4)[0],
                    marker=struct.unpack_from('<I',after,12)[0],normal=struct.unpack_from('<3f',after,0x64),
                    branches=list(self.branches),query_changed_offsets=[i for i in range(256) if query[i]!=after[i]],
                    contact_changed_offsets=[i for i in range(96) if globals_before[i]!=g[i]])


def probe(executable):
    original=OriginalEdges(executable)
    cases={}
    for name,x,y in [('vertex',-.2,-.2),('edge',1,-.2),('interior',1,1),('miss',-2,-2),('tangent',1,-.5)]:
        cases[name]=original.run((x,y,-2),(x,y,2),.5,special=True)
    cases['vertex_lower_bound']=original.run((-.2,-.2,-2),(-.2,-.2,2),.5,lower=.9,special=True)
    cases['vertex_global_scale']=original.run((-.2,-.2,-2),(-.2,-.2,2),.5,global_scale=1,special=True)
    cases['edge_lower_bound']=original.run((1,-.2,-2),(1,-.2,2),.5,lower=.9,special=True)
    cases['edge_global_scale']=original.run((1,-.2,-2),(1,-.2,2),.5,global_scale=1,special=True)
    cases['vertex_no_special']=original.run((-.2,-.2,-2),(-.2,-.2,2),.5)
    cases['edge_upper_bound']=original.run((1,-.2,-2),(1,-.2,2),.5,upper=.1)
    if cases['vertex']['hit']!=1 or 'vertex' not in cases['vertex']['branches']:raise ValueError('Vertex fixture missed')
    if cases['edge']['hit']!=1 or 'edge' not in cases['edge']['branches']:raise ValueError('Edge fixture missed')
    if cases['miss']['hit'] or cases['edge_upper_bound']['hit']:raise ValueError('Rejection fixture hit')
    for name,offset_squared in [('vertex',.08),('edge',.04)]:
        hit=cases[name]
        analytic=(2-math.sqrt(.25-offset_squared))/4
        if abs(hit['fraction']-analytic)>1e-7 or hit['marker']!=1:
            raise ValueError('Analytic time/marker mismatch')
        if any(i not in set(range(4,8))|set(range(12,16))|set(range(100,112)) for i in hit['query_changed_offsets']):
            raise ValueError('Unexpected query state write')
        if cases[name+'_lower_bound']!=hit:
            raise ValueError('Lower bound affected isolated contact')
    if cases['vertex']['contact_changed_offsets']!=list(range(92,96)):
        raise ValueError('Vertex special-object contract changed')
    if cases['edge']['contact_changed_offsets'] or cases['vertex_no_special']['contact_changed_offsets']:
        raise ValueError('Unexpected contact metadata change')
    if cases['edge_global_scale']!=cases['edge']:
        raise ValueError('Global scale affected edge fixture')
    if cases['vertex_global_scale']['fraction']!=cases['vertex']['fraction'] or cases['vertex_global_scale']['normal']==cases['vertex']['normal']:
        raise ValueError('Vertex global-scale dependency changed')
    for name in ('interior','miss','tangent','edge_upper_bound'):
        if cases[name]['hit'] or cases[name]['query_changed_offsets'] or cases[name]['contact_changed_offsets']:
            raise ValueError('Miss mutated state')
    return dict(result='PASS',cases=cases,scope='Original 0x428260 execution on a synthetic quad; no native edge/vertex implementation or actor response comparison.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('executable',type=Path)
    a=p.parse_args();print(json.dumps(probe(a.executable),indent=2,allow_nan=False))
