"""Compare complete original450bd0 timeline flags and speed control, no hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_camera_timeline import Timeline

def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);stack=base+32768;stop=base+60000
    fn=c.CDLL(str(library.resolve())).messiah_camera_timeline_control
    fn.argtypes=[c.POINTER(Timeline),c.c_int32,c.c_int32,c.c_uint32]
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
    assert fn(None,1,8,0)==-1
    return dict(result='PASS',cases=4096,scope='Complete450bd0 without hooks; all48 timeline bytes, flags operations, signed speed including extremes, unknown selectors/modes no-op. No VM dispatch.')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--exe',type=Path,required=True);p.add_argument('--library',type=Path,required=True)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
