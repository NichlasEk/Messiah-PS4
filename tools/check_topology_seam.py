"""Compare full-selected seam ordering against complete original 46c6b0."""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
class Vertex(c.Structure):
    _fields_=[('entry',c.c_uint32),('owner_entry',c.c_uint32),('closing',c.c_uint8)]
class Triangle(c.Structure):
    _fields_=[('index',c.c_uint32*3)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x100000)
    inst=base;dcr=base+0x100;parts=[base+0x200,base+0x300];groups=[base+0x400,base+0x500]
    header=base+0x600;entries=base+0x1000;records=base+0x2000;expanded=base+0x4000;pose=base+0x8000
    dest=base+0x10000;refs=base+0x20000;packed=base+0x30000;stack=base+0xf0000;stop=stack+4096
    def put(a,fmt,*v):u.mem_write(a,struct.pack('<'+fmt,*v))
    put(inst+0x5c,'I',pose);put(pose,'12f',1,0,0,0,1,0,0,0,1,0,0,0)
    put(dcr+40,'2I',*parts)
    for p,g in zip(parts,groups):
        put(p,'B',1);put(p+36,'I',g);put(g,'4BI',0,2,255,0,records)
    put(parts[1]+28,'I',header);put(0x5d319c,'I',0x46a820);put(0x5d3230,'I',base+0x9000)
    lib=c.CDLL(str(library.resolve()));lib.messiah_topology_seam.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint16,c.c_uint16,c.POINTER(Vertex),c.c_size_t,c.POINTER(Triangle),c.c_size_t,c.POINTER(c.c_size_t),c.POINTER(c.c_size_t)]
    rng=random.Random(0x46c6b0);total=0
    for case in range(2048):
        n=rng.randrange(2,129);sides=[0,1]+[rng.randrange(2) for _ in range(n-2)];rng.shuffle(sides)
        data=b''.join(struct.pack('<HHHBB',side,0,i,i%256,(i+31)%256) for i,side in enumerate(sides))
        u.mem_write(entries,data);put(header,'BBHI',0,255,n,entries)
        override=case%2;put(parts[1]+20,'H',0x180 if override else 0)
        for i in range(n):
            put(records+10*i,'hhhBBH',i,-1,-1,i%256,(i+31)%256,0x100)
            put(expanded+32*i,'4fI3f',i+1,0,0,1,0,0,0,0)
        for addr,value in [(0x5d3210,dest),(0x5d320c,refs),(0x5d3218,packed),(0x5d31fc,0),(0x5d3204,0),(0x5d3200,0),(0x5d31f8,0)]:put(addr,'I',value)
        put(stack,'9I',stop,inst,dcr,parts[1],1,0,0,expanded,123)
        u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x46c6b0,stop,count=1000000)
        assert u.reg_read(UC_X86_REG_EIP)==stop,case
        nv=struct.unpack('<I',u.mem_read(0x5d3204,4))[0];nt=struct.unpack('<I',u.mem_read(0x5d31fc,4))[0]
        vb=(Vertex*(n+2))();tb=(Triangle*n)();vc=c.c_size_t();tc=c.c_size_t();buf=c.create_string_buffer(data)
        assert lib.messiah_topology_seam(buf,len(data),n,1,0,vb,n+2,tb,n,c.byref(vc),c.byref(tc))==0
        assert (vc.value,tc.value)==(nv,nt),(case,sides,vc.value,tc.value,nv,nt)
        for i in range(nt):
            a,b,d,flags,material=struct.unpack('<4HI',u.mem_read(dest+12*i,12))
            assert list(tb[i].index)==[a,d,b],(case,i,list(tb[i].index),[a,d,b])
            assert material==123
        for i in range(nv):
            idx=struct.unpack('<H',u.mem_read(refs+16*i,2))[0]
            x=struct.unpack('<f',u.mem_read(packed+(idx//4)*0x110+(idx%4)*4,4))[0]
            assert x==vb[i].entry+1,(case,i,x,vb[i].entry,idx)
            uv=struct.unpack('<2f',u.mem_read(refs+16*i+8,8))
            scale=struct.unpack('<f',u.mem_read(0x4f7180,4))[0]
            expected_u=255 if vb[i].closing else vb[i].entry%256
            expected_v=((vb[i].owner_entry if override and sides[vb[i].entry]==0 else vb[i].entry)+31)%256
            expected=struct.unpack('<2f',struct.pack('<2f',expected_u*scale,expected_v*scale))
            assert uv==expected,(case,i,uv,expected)
        total+=nt
    return dict(result='PASS',cases=2048,triangles=total,scope='Complete 46c6b0 without hooks; full-selected two-part seams, emitted vertex sources and triangle order/material. UV including owner override and closing U; no LOD.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
