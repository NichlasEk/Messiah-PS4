"""Compare complete46bf50 packed cyclic stream join without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
class Triangle(c.Structure):
    _fields_=[('index',c.c_uint16*3),('flags',c.c_uint16),('material',c.c_uint32)]
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;u.mem_map(base,0x10000);ap=base;bp=base+4096;dest=base+8192;stack=base+32768;stop=stack+4096
    lib=c.CDLL(str(library.resolve()));lib.messiah_topology_join.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_void_p,c.c_size_t,c.c_size_t,c.c_uint32,c.c_size_t,c.POINTER(Triangle),c.c_size_t,c.POINTER(c.c_size_t)]
    rng=random.Random(0x46bf50);cases=triangles=original_bound=0
    for n in range(2048):
        na=rng.randrange(1,65);nb=rng.randrange(1,65);arrays=[];selected=[]
        for count in (na,nb):
            data=bytearray((count+1)*10);us=sorted(rng.randrange(256) for _ in range(count))
            flags=[0x100 if rng.randrange(3) else 0 for _ in range(count)];flags[0]|=0x100
            for i in range(count):data[i*10+6]=us[i];struct.pack_into('<H',data,i*10+8,flags[i]|rng.choice([0,0,0,0x20,0x40,0x60]))
            arrays.append(data);selected.append(sum(bool(f&0x100) for f in flags))
        a,b=arrays;ab=c.create_string_buffer(bytes(a));bb=c.create_string_buffer(bytes(b));material=rng.randrange(2**32)
        u.mem_write(ap,bytes(a));u.mem_write(bp,bytes(b));u.mem_write(dest,b'\xa5'*4096)
        u.mem_write(0x5d3210,struct.pack('<I',dest));u.mem_write(0x5d3204,struct.pack('<I',0));u.mem_write(0x5d31fc,struct.pack('<I',0))
        u.mem_write(stack,struct.pack('<7I',stop,material,bp,ap,nb<<16,na,selected[0]+1));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x46bf50,stop,count=200000)
        if u.reg_read(UC_X86_REG_EIP)!=stop:
            rejected=(Triangle*(na+nb+2))();nr=c.c_size_t(999)
            assert lib.messiah_topology_join(ab,len(a),na,bb,len(b),nb,material,100000,rejected,len(rejected),c.byref(nr))==-1
            assert nr.value==999 and bytes(rejected)==bytes(len(rejected)*12)
            original_bound+=1;continue
        length=(struct.unpack('<I',u.mem_read(0x5d3210,4))[0]-dest)//12
        out=(Triangle*(na+nb+2))();written=c.c_size_t()
        rc=lib.messiah_topology_join(ab,len(a),na,bb,len(b),nb,material,100000,out,len(out),c.byref(written))
        assert rc==0,(n,na,nb,selected,rc)
        expected=bytes(u.mem_read(dest,length*12));actual=bytes(out)[:written.value*12]
        assert actual==expected,(n,na,nb,selected,written.value,length,actual.hex(),expected.hex())
        assert bytes(u.mem_read(ap,len(a)))==bytes(a) and bytes(u.mem_read(bp,len(b)))==bytes(b)
        assert struct.unpack('<I',u.mem_read(0x5d3204,4))[0]==selected[0]+1
        assert struct.unpack('<I',u.mem_read(0x5d31fc,4))[0]==length
        cases+=1;triangles+=length
    return dict(result='PASS',cases=cases,triangles=triangles,original_instruction_bound=original_bound,scope='Complete46bf50 no hooks, packed indices/runflags/material and immutable inputs; zero base, positive rows with selected first point, zero trailing sentinel.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
