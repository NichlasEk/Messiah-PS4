"""Compare full query103 and Call135 handler against original shared flag globals."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_game_counter import Game
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;stack=base+32768;frame=base+49152;stop=base+60000;u.mem_map(base,65536)
    lib=c.CDLL(str(library.resolve()));query=lib.messiah_game_query;query.argtypes=[c.POINTER(Game),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    write=lib.messiah_game_script_flag;write.argtypes=[c.POINTER(Game),c.c_uint16,c.c_int16]
    rng=random.Random(103135)
    for case in range(8192):
        flags=rng.getrandbits(32);last=rng.randrange(-2147483648,2147483648)
        state=Game();state.valid=48;state.script_flags=flags;state.last_script_flag=last
        mask=rng.choice([-1,0,1,31,32,63,-32,-2147483648,rng.randrange(-2147483648,2147483648)])
        u.mem_write(0x4fdb18,struct.pack('<I',flags));u.mem_write(0x5ce310,struct.pack('<i',last))
        u.mem_write(stack,struct.pack('<IIIIiI',stop,base,0,103,mask,base+4096));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x44e1f0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        result=c.c_int32();assert not query(c.byref(state),103,mask,c.byref(result))
        assert result.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value and state.script_flags==flags,case
        assert bytes(u.mem_read(0x4fdb18,4))==struct.pack('<I',flags)
        mode=rng.choice([8,36,38,0,65535]);bit=rng.randrange(-32768,32768)
        op=bytearray(32);op[0]=4;op[1]=rng.choice([0,1,16,17]);struct.pack_into('<IHh',op,4,135,mode,bit)
        u.mem_write(base,bytes(op));u.mem_write(frame-0x3a8,struct.pack('<I',base));u.reg_write(UC_X86_REG_EBP,frame);u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x456540,0x45ea56,count=1000);assert u.reg_read(UC_X86_REG_EIP)==0x45ea56
        assert not write(c.byref(state),mode,bit)
        assert struct.pack('<I',state.script_flags)==bytes(u.mem_read(0x4fdb18,4)),case
        assert struct.pack('<i',state.last_script_flag)==bytes(u.mem_read(0x5ce310,4)),case
    return dict(result='PASS',queries=8192,mutations=8192,scope='Full44e1f0 query103 and456540 Call135 handler through45ea56; no hooks. Full-mask reads, x86 masked shifts, signed return/index, non-consuming reads, OR/clear/no-op and last-index side effect. No original level/save initialization proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
