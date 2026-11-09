"""Compare query6 and its actual4408d0 generator state without hooks."""
import argparse,ctypes as c,hashlib,json,random,struct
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
    lib=c.CDLL(str(library.resolve()));lib.messiah_game_random_set.argtypes=[c.POINTER(Game),c.POINTER(c.c_uint32)]
    lib.messiah_game_random_query.argtypes=[c.POINTER(Game),c.POINTER(c.c_int32)]
    rng=random.Random(4408);observed=set()
    for case in range(2048):
        seed=(c.c_uint32*3)(*[rng.getrandbits(32) for _ in range(3)])
        if case<4: seed=(c.c_uint32*3)(*[(0,1,0xffffffff,0x80000000)[case]]*3)
        if case==4:seed=(c.c_uint32*3)(4148550645,2265708939,1169538886)
        game=Game();game.counter=123;game.valid=1
        assert not lib.messiah_game_random_set(c.byref(game),seed)
        u.mem_write(0x4f70f4,bytes(seed));sentinel=rng.randbytes(12);u.mem_write(0x4f70dc,sentinel)
        for step in range(4):
            u.mem_write(stack,struct.pack('<IIIIiI',stop,0,0,6,rng.randrange(-2147483648,2147483648),0))
            u.reg_write(UC_X86_REG_ESP,stack);u.emu_start(0x44e1f0,stop,count=1000)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            value=c.c_int32(-1);assert not lib.messiah_game_random_query(c.byref(game),c.byref(value))
            assert value.value==c.c_int32(u.reg_read(UC_X86_REG_EAX)).value
            assert bytes(game.script_random)==bytes(u.mem_read(0x4f70f4,12))
            assert bytes(u.mem_read(0x4f70dc,12))==sentinel and game.counter==123 and game.valid==257
            observed.add(value.value)
    return dict(result='PASS',cases=8192,distinct_outputs=len(observed),scope='Full44e1f0 query6 and4408d0, no hooks. Output and all three next words, consecutive draws, arbitrary masks, unchanged animation generator. Explicit seeds; no lifecycle/initialization claim.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
