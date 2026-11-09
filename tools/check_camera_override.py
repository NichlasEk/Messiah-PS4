"""Compare original query79 signed global byte across all256 patterns."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path
from check_game_counter import Game
def check(exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);im=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(im)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,im)
    stack=0x10008000;stop=0x1000f000;u.mem_map(0x10000000,65536)
    lib=c.CDLL(str(library.resolve()));lib.messiah_game_query.argtypes=[c.POINTER(Game),c.c_int16,c.c_int32,c.POINTER(c.c_int32)]
    lib.messiah_game_camera_override_set.argtypes=[c.POINTER(Game),c.c_uint8]
    cases=0
    for byte in range(256):
        for mask in (0,-1,-2147483648,2147483647):
            game=Game();game.counter=123;game.valid=1
            assert not lib.messiah_game_camera_override_set(c.byref(game),byte)
            before=bytes(game);value=c.c_int32(99)
            u.mem_write(0x7fddb8,bytes([byte]));u.mem_write(stack,struct.pack('<IIIIiI',stop,0,0,79,mask,0))
            u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x44e1f0,stop,count=1000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            assert not lib.messiah_game_query(c.byref(game),79,mask,c.byref(value))
            assert value.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value
            assert bytes(game)==before and bytes(u.mem_read(0x7fddb8,1))==bytes([byte]);cases+=1
    return dict(result='PASS',cases=cases,scope='Full original44e1f0 query79, no hooks, all256 byte patterns/four masks, no actor access or state consumption. Snapshot semantics, not camera mode lifecycle.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
