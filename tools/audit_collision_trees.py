"""Validate original 3DX sphere-tree blocks with the native bounded decoder."""
import argparse
import ctypes as c
import json
from pathlib import Path
import struct
from mesh3dx import read_meshes


class Node(c.Structure):
    _fields_=[('center',c.c_float*3),('radius',c.c_float),('left',c.c_size_t),('right',c.c_size_t),('leaf',c.c_uint16)]


def audit(root,library):
    native=c.CDLL(str(library.resolve()))
    native.messiah_collision_tree_load.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Node),c.c_size_t,c.POINTER(c.c_size_t),c.POINTER(c.c_size_t)]
    native.messiah_collision_candidates.argtypes=[c.POINTER(Node),c.c_size_t,c.c_size_t,c.POINTER(c.c_float),c.c_float,c.POINTER(c.c_uint16),c.c_size_t,c.POINTER(c.c_size_t),c.c_size_t,c.c_size_t,c.POINTER(c.c_size_t)]
    totals=dict(files=0,trees=0,nodes=0,leaves=0,queried_trees=0)
    for path in sorted(root.rglob('*')):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes(); geometry=read_meshes(data)
        start=geometry['geometry_end']+struct.unpack_from('<I',data,40)[0]
        size=struct.unpack_from('<I',data,44)[0]
        blob=data[start:start+size];cursor=0
        for ordinal in range(len(geometry['meshes'])+1):
            remaining=blob[cursor:]; count=c.c_size_t();consumed=c.c_size_t()
            status=native.messiah_collision_tree_load(remaining,len(remaining),None,0,c.byref(count),c.byref(consumed))
            if status not in (0,-2):raise ValueError(f'{path.name}: tree {ordinal} malformed')
            nodes=(Node*count.value)()
            if native.messiah_collision_tree_load(remaining,len(remaining),nodes,len(nodes),c.byref(count),c.byref(consumed)):
                raise ValueError('Native load failed')
            # All original nodes must be reachable exactly once in these trees.
            pending=[0] if nodes else [];seen=set();leaves=[]
            while pending:
                index=pending.pop()
                if index in seen:raise ValueError(f'{path.name}: repeated tree node')
                seen.add(index);node=nodes[index]
                raw=struct.unpack_from('<4fII',remaining,4+index*24)
                if tuple(node.center)+(node.radius,)!=raw[:4]:raise ValueError('Sphere decode mismatch')
                if raw[4]:
                    if (node.left,node.right)!=(raw[4],raw[5]):raise ValueError('Child decode mismatch')
                    pending.extend((node.right,node.left))
                else:
                    if node.left!=c.c_size_t(-1).value or node.leaf!=raw[5]&65535:raise ValueError('Leaf decode mismatch')
                    totals['leaves']+=1;leaves.append(node.leaf)
            if len(seen)!=len(nodes):raise ValueError(f'{path.name}: unreachable nodes')
            if nodes:
                output=(c.c_uint16*len(leaves))();workspace=(c.c_size_t*len(nodes))();found=c.c_size_t()
                center=(c.c_float*3)(0,0,0)
                status=native.messiah_collision_candidates(nodes,len(nodes),0,center,c.c_float(3.4e38),output,len(output),workspace,len(workspace),len(nodes),c.byref(found))
                if status or found.value!=len(leaves) or list(output)!=leaves:raise ValueError('Real-tree candidate order mismatch')
                totals['queried_trees']+=1
            cursor+=consumed.value;totals['trees']+=1;totals['nodes']+=len(nodes)
        if cursor!=len(blob):raise ValueError(f'{path.name}: unconsumed tree bytes')
        totals['files']+=1
    return dict(result='PASS',**totals,scope='Real serialized scene/object trees decoded; no polygon intersection or gameplay proof.')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(audit(a.root,a.library),indent=2))
