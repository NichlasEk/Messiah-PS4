"""Compare query27 and isolated descriptor index/flags initialization with original."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_game_counter import Game
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,UC_X86_REG_EBX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    base=0x10000000;stack=base+32768;stop=base+60000;u.mem_map(base,65536)
    lib=c.CDLL(str(library.resolve()));query=lib.messiah_game_query;query.argtypes=[c.POINTER(Game),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    init=lib.messiah_game_level_index_initialize;init.argtypes=[c.POINTER(Game),c.c_int8]
    rng=random.Random(27)
    for case in range(8192):
        index=rng.getrandbits(32);mask=rng.randrange(-2147483648,2147483648)
        state=Game();state.valid=64;state.level_index=index
        before=bytes(state)
        u.mem_write(0x4fdb1c,struct.pack('<I',index))
        u.mem_write(stack,struct.pack('<IIIIiI',stop,base,0,27,mask,base+4096));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x44e1f0,stop,count=1000);assert u.reg_read(UC_X86_REG_EIP)==stop
        result=c.c_int32();assert not query(c.byref(state),27,mask,c.byref(result))
        assert result.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value and bytes(state)==before,case
        assert bytes(u.mem_read(0x4fdb1c,4))==struct.pack('<I',index)
    for byte in range(256):
        state=Game();state.last_script_flag=123;state.valid=32
        u.mem_write(base,bytes([byte]));u.reg_write(UC_X86_REG_EBX,base);u.reg_write(UC_X86_REG_EAX,0)
        u.emu_start(0x443789,0x4437ae,count=100);assert u.reg_read(UC_X86_REG_EIP)==0x4437ae
        assert not init(c.byref(state),c.c_int8(byte))
        assert struct.pack('<II',state.script_flags,state.level_index)==bytes(u.mem_read(0x4fdb18,8)),byte
        assert state.valid==112 and state.last_script_flag==123
    return dict(result='PASS',queries=8192,descriptor_bytes=256,scope='Full query27 without hooks; isolated443789..4437ae index/flags outputs for all signed descriptor bytes. Other initialization writes are not implemented; no full level-start proof.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
