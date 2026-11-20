"""Compare type29 raw particle operands against original45b9b0, without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_actor_variables import Variables

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;actor=base+4096;local=base+8192;glob=base+12288;params=base+16384;frame=base+49152;u.mem_map(base,65536)
    u.mem_write(actor+0x218,struct.pack('<I',local));u.mem_write(0x5d25c8,struct.pack('<I',glob))
    class Particle(c.Structure):
        _fields_=[('template',c.c_uint32),('vectors',(c.c_float*3)*2),('override',c.c_int32),('selector',c.c_int16),('mode',c.c_uint8)]
    lib=c.CDLL(str(library.resolve()));fn=lib.messiah_script_particle_decode
    fn.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Variables),c.POINTER(Variables),c.c_void_p,c.c_size_t,c.POINTER(Particle)]
    model=base+18000;matrices=base+20000
    u.mem_write(actor+0x10,struct.pack('<I',model))
    u.mem_write(model+0x4c,struct.pack('<I',matrices))
    u.mem_write(model+0x5c,struct.pack('<I',matrices))
    trigger=base+22000;mesh=base+22500;scene=base+23000
    matrix=(0.,0.,-1.,0.,1.,0.,1.,0.,0.,12.,50.,-20.)
    u.mem_write(mesh+0x9c,struct.pack('<12f',*matrix))
    u.mem_write(0x715320,struct.pack('<I',scene))
    u.mem_write(scene,struct.pack('<H',82)+b'\0\0S1R12\0')
    u.mem_write(0x715f1c,b'S1R12\0')
    rng=random.Random(29)
    for case in range(4096):
        flags=rng.choice([0,16,32,48,4,20,36,52,68,84,100,116])
        second_offset=44;table=[]
        for address in [local,glob]:
            b=bytearray(rng.randbytes(56))
            for i,t in enumerate([2,1,5,4]):b[i*8+2]=t
            struct.pack_into('<I',b,4,32);struct.pack_into('<I',b,20,second_offset)
            struct.pack_into('<f',b,12,rng.uniform(-32768,32767))
            struct.pack_into('<f',b,28,rng.uniform(-1e6,1e6))
            table.append(b);relocated=bytearray(b)
            struct.pack_into('<I',relocated,4,address+32);struct.pack_into('<I',relocated,20,address+second_offset);u.mem_write(address,bytes(relocated))
        pb=None;u.mem_write(0x5ce328,struct.pack('<I',0))
        op=bytearray(32);op[0]=29;op[1]=flags
        struct.pack_into('<H',op,10,rng.choice([0,2]));struct.pack_into('<H',op,2,rng.choice([0,2]))
        struct.pack_into('<H',op,8,rng.randrange(9))
        struct.pack_into('<I',op,4,rng.randrange(64));op[16]=rng.randrange(256)
        struct.pack_into('<i',op,12,3 if flags&4 else rng.randrange(-2147483648,2147483648))
        lb=c.create_string_buffer(bytes(table[0]));gb=c.create_string_buffer(bytes(table[1]));lv=Variables(c.addressof(lb),56,4,56);gv=Variables(c.addressof(gb),56,4,56)
        buf=c.create_string_buffer(bytes(op));u.mem_write(base,bytes(op));u.mem_write(frame+8,struct.pack('<I',actor));u.mem_write(frame-0x3a8,struct.pack('<I',base))
        u.reg_write(UC_X86_REG_ESP,frame-8192);u.reg_write(UC_X86_REG_EBP,frame)
        u.emu_start(0x45b9b0,0x43af10,count=2000)
        assert u.reg_read(UC_X86_REG_EIP)==0x43af10
        stack=u.reg_read(UC_X86_REG_ESP)
        args=struct.unpack('<9I',u.mem_read(stack+4,36))
        out=Particle()
        assert not fn(buf,32,c.byref(lv),c.byref(gv),None,0,c.byref(out))
        assert out.template==args[0] and out.override==c.c_int32(args[5]).value
        assert out.selector==args[6] and out.mode==args[8]&255
        assert args[3]==matrices+48*out.selector and args[4]==actor and args[7]&65535==0
        assert bytes(out.vectors)==bytes(u.mem_read(args[1],12))+bytes(u.mem_read(args[2],12))
        for address,outbuf,original in [(local,lb,table[0]),(glob,gb,table[1])]:
            assert outbuf.raw[:56]==bytes(original)
        if case<1024:
            # Original -3 uses the selected mesh, then passes detached world vectors.
            # Finite inputs exercise real 467020/467080 and the real room-name lookup.
            negative=bytearray(op);struct.pack_into('<h',negative,8,-3)
            u.mem_write(base,bytes(negative))
            for owner in (local,glob):
                for off in (32,44):
                    u.mem_write(owner+off,struct.pack('<3f',case+1.,off*.5,owner-local-15.))
            u.mem_write(0x5d2594,struct.pack('<I',trigger))
            u.mem_write(trigger+56,struct.pack('<I',mesh))
            u.reg_write(UC_X86_REG_ESP,frame-8192)
            u.emu_start(0x45b9b0,0x43af10,count=2000)
            assert u.reg_read(UC_X86_REG_EIP)==0x43af10
            args=struct.unpack('<9I',u.mem_read(u.reg_read(UC_X86_REG_ESP)+4,36))
            assert args[3:5]==(0,0) and args[6]==0xfffffffd and args[7]&65535==82
            for i,(flag,offset) in enumerate(((16,10),(32,2))):
                owner=glob if flags&flag else local
                ref=struct.unpack_from('<H',op,offset)[0]
                ptr=struct.unpack('<I',u.mem_read(owner+ref*8+4,4))[0]
                x,y,z=struct.unpack('<3f',u.mem_read(ptr,12))
                expected=(z+12.,y+50.,-x-20.) if i==0 else (z,y,-x)
                assert struct.unpack('<3f',u.mem_read(args[i+1],12))==expected
            for current,linked in ((0,mesh),(trigger,0)):
                u.mem_write(0x5d2594,struct.pack('<I',current))
                u.mem_write(trigger+56,struct.pack('<I',linked))
                u.reg_write(UC_X86_REG_ESP,frame-8192)
                u.emu_start(0x45b9b0,0x45ea56,count=2000)
                assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        # Invalid vector reference must not publish a partial request.
        bad=bytearray(op);struct.pack_into('<H',bad,10,99)
        before=bytes(out);badbuf=c.create_string_buffer(bytes(bad))
        assert fn(badbuf,32,c.byref(lv),c.byref(gv),None,0,c.byref(out))==-1
        assert bytes(out)==before
    return dict(result='PASS',cases=4096,trigger_mesh_cases=1024,missing_trigger_or_mesh=2048,scope='Original45b9b0 through entry43af10, no hooks. Compared raw vectors, template, signed override after float rounding, mode, root/bone selector and original matrix/actor arguments. Includes selected-trigger transform -3 and missing trigger/mesh exits. Stops before particle construction.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
