"""Compare complete original450bd0 timeline flags and speed control, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_camera_timeline import Timeline
from check_scalar_runtime import Scope

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768;stop=base+60000
    fn=c.CDLL(str(library.resolve())).messiah_camera_timeline_control
    fn.argtypes=[c.POINTER(Timeline),c.c_int32,c.c_int32,c.c_uint32]
    decode=c.CDLL(str(library.resolve())).messiah_script_camera_timeline_decode
    decode.argtypes=[c.c_void_p,c.c_size_t,c.POINTER(Scope),c.POINTER(c.c_int32),c.POINTER(c.c_int32),c.POINTER(c.c_uint32)]
    actor=base;opaddr=base+4096;local=base+8192;glob=base+12288;frame=base+24576
    for at,ptr in [(actor+0x218,local),(0x5d25c8,glob),(frame+8,actor),(frame-0x3a8,opaddr),(0x5ce328,0)]:u.mem_write(at,struct.pack('<I',ptr))
    assert struct.unpack_from('<I',image,0x80aae0+94*4-pe.OPTIONAL_HEADER.ImageBase)[0]==0x4548f0
    rng=random.Random(0x450bd0)
    for case in range(4096):
        selector=[1,2,0,-1,3][case%5]
        mode=([8,0x24,0x26,0x23,0,99][case//5%6] if selector==1 else rng.randrange(-2147483648,2147483648))
        if selector==2 and case<100:mode=[-2147483648,2147483647,-1,0,1][case//5%5]
        value=rng.getrandbits(32)
        state=Timeline.from_buffer_copy(bytes(rng.getrandbits(8) for _ in range(c.sizeof(Timeline))))
        before=bytes(state)
        u.mem_write(0x7fdd5c,before[16:20]);u.mem_write(0x7fdd48,before[12:16])
        u.mem_write(stack,struct.pack('<IIiiI',stop,0,selector,mode,value));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x450bd0,stop,count=2000);assert u.reg_read(UC_X86_REG_EIP)==stop
        assert fn(c.byref(state),selector,mode,value)==0
        expected=before[:12]+bytes(u.mem_read(0x7fdd48,4))+bytes(u.mem_read(0x7fdd5c,4))+before[20:]
        assert bytes(state)==expected,(case,selector,mode)
    for case in range(4096):
        tables=[]
        for _ in range(2):
            table=bytearray(32)
            for i in range(4):
                table[i*8+2]=rng.choice([0,1,4])
                struct.pack_into('<i' if table[i*8+2]==0 else '<f',table,i*8+4,rng.randrange(-2147483648,2147483648) if table[i*8+2]==0 else rng.uniform(-1e20,1e20))
            tables.append(bytes(table))
        lb=c.create_string_buffer(tables[0]);gb=c.create_string_buffer(tables[1]);scope=Scope(c.addressof(lb),c.addressof(gb),None,4,4,0)
        op=bytearray(32);op[0]=4;op[1]=rng.choice([0,2,32]);struct.pack_into('<I',op,4,94)
        selector=rng.choice([1,2,-1]);value=rng.randrange(-32768,32768)
        operand=rng.randrange(4) if op[1] else rng.choice([8,0x24,0x26,0x23,-32768,32767,2000])
        struct.pack_into('<h',op,2,value);struct.pack_into('<hh',op,8,selector,operand)
        before=bytes(rng.getrandbits(8) for _ in range(c.sizeof(Timeline)));state=Timeline.from_buffer_copy(before)
        for at,data in [(local,tables[0]),(glob,tables[1]),(opaddr,bytes(op)),(0x7fdd48,before[12:16]),(0x7fdd5c,before[16:20])]:u.mem_write(at,data)
        u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x4548f0,0x45ea56,count=5000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        sel=c.c_int32();mode=c.c_int32();val=c.c_uint32()
        assert decode(bytes(op),32,c.byref(scope),c.byref(sel),c.byref(mode),c.byref(val))==0
        assert sel.value==selector and val.value==value&0xffffffff
        assert fn(c.byref(state),sel,mode,val)==0
        expected=before[:12]+bytes(u.mem_read(0x7fdd48,4))+bytes(u.mem_read(0x7fdd5c,4))+before[20:]
        assert bytes(state)==expected,('dispatch',case)
    assert fn(None,1,8,0)==-1
    return dict(result='PASS',cases=4096,dispatch_cases=4096,scope='Complete450bd0 without hooks; all48 timeline bytes, flags operations, signed speed including extremes, unknown selectors/modes no-op. Also complete4548f0 Call94 block with real scalar resolver and handler; immediate/local/global operands and original integer conversion.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
