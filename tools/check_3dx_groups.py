"""Compare original41d4f0 group/node graph and auxiliary reads with native spans."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from native_assets import NativeAssets,View,Mesh,Texture
class Group(c.Structure):
    _fields_=[('record_offset',c.c_size_t),('first',c.c_size_t),('count',c.c_uint16),('flags',c.c_uint16)]
class Node(c.Structure):
    _fields_=[('record_offset',c.c_size_t),('links_offset',c.c_size_t),('auxiliary_offset',c.c_size_t),('group',c.c_size_t),('links',c.c_uint8)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,0x2000000);scene=base+4096;pool=base+0x10000;blob=base+0x400000;stack=base+0x1f00000;stop=stack+4096;allocator=stop+16
    read=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
    def put(a,n):u.mem_write(a,struct.pack('<I',n&0xffffffff))
    put(0x4fda64,allocator);cursor=0;reads=[]
    def hook(uc,address,size,unused):
        nonlocal cursor
        if address not in (0x424b50,allocator):return
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==allocator:
            assert read(sp+4)==nn*28;ptr=pool
        else:
            assert read(sp+4)==123
            dst=read(sp+8);length=read(sp+12);assert cursor+length<=len(data)
            ptr=dst or blob+cursor
            if length:uc.mem_write(ptr,data[cursor:cursor+length])
            reads.append((cursor,length));cursor+=length
        uc.reg_write(UC_X86_REG_EAX,ptr);uc.reg_write(UC_X86_REG_EIP,read(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,hook)
    lib=NativeAssets(library).lib
    lib.messiah_3dx_groups.argtypes=[c.POINTER(View),c.POINTER(Group),c.c_size_t,c.POINTER(Node),c.c_size_t,c.c_size_t]
    lib.messiah_3dx_group_link.argtypes=[c.POINTER(View),c.POINTER(Node),c.c_size_t,c.POINTER(c.c_size_t)]
    stats=dict(files=0,groups=0,nodes=0,links=0,auxiliary=0)
    for path in sorted(root.iterdir()):
        if path.suffix.lower()!='.3dx':continue
        data=path.read_bytes();nm=struct.unpack_from('<H',data,2)[0];nt=struct.unpack_from('<H',data,16)[0];ng,nn=struct.unpack_from('<2H',data,36)
        meshes=(Mesh*nm)();textures=(Texture*nt)();source=c.create_string_buffer(data);view=View()
        assert not lib.messiah_3dx_open(c.byref(view),source,len(data),meshes,nm,textures,nt)
        groups=(Group*ng)();nodes=(Node*nn)()
        assert not lib.messiah_3dx_groups(c.byref(view),groups,ng,nodes,nn,2*(ng+nn*256)),path.name
        cursor=128+152*struct.unpack_from('<H',data,22)[0];start=cursor;reads.clear()
        u.mem_write(base,data[:128]);put(scene+28,base);u.mem_write(stack,struct.pack('<III',stop,123,scene));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x41d4f0,stop,count=2000000);assert u.reg_read(UC_X86_REG_EIP)==stop
        expected=[] if not ng else [(start,ng*16)];counted=ng*16+nn*28
        for g,group in enumerate(groups):
            assert group.record_offset==start+16*g and read(blob+start+16*g+12)==pool+group.first*28
            expected.append((nodes[group.first].record_offset if group.count else sum(n for _,n in expected)+start,group.count*28))
            for j in range(group.first,group.first+group.count):
                node=nodes[j];assert node.group==g
                assert read(pool+j*28+20)==blob+node.links_offset
                expected.append((node.links_offset,node.links*4));counted+=node.links*4
                for k in range(node.links):
                    target=c.c_size_t();assert not lib.messiah_3dx_group_link(c.byref(view),c.byref(node),k,c.byref(target))
                    assert read(blob+node.links_offset+4*k)==pool+target.value*28
                    stats['links']+=1
                if node.auxiliary_offset:
                    assert read(pool+j*28+24)==blob+node.auxiliary_offset;expected.append((node.auxiliary_offset,280));stats['auxiliary']+=1
        assert reads==expected,(path.name,reads,expected)
        assert u.reg_read(UC_X86_REG_EAX)==counted
        assert source.raw[:len(data)]==data
        stats['files']+=1;stats['groups']+=ng;stats['nodes']+=nn
    return dict(result='PASS',**stats,scope='Complete41d4f0 with only allocation/file-read hooks. Group/node/link/auxiliary spans and original pointer relocation checked; no graph execution.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
