"""Check original Call1 dispatch and empty attached-chain behavior, without hooks."""
import argparse, hashlib, json, random, struct
from pathlib import Path

def check(exe):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw); image = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    actor = 0x10000000; op = actor+4096; frame = actor+32768; stack = actor+49152
    u.mem_map(actor, 65536); rng = random.Random(451680)
    for mode in range(256):
        state = bytearray(rng.getrandbits(8) for _ in range(0x280))
        struct.pack_into('<I', state, 0x230, 0)
        operation = bytearray([255]*32); operation[0] = 4
        struct.pack_into('<I', operation, 4, 1); operation[8] = mode
        u.mem_write(actor, bytes(state)); u.mem_write(op, bytes(operation))
        u.mem_write(frame+8, struct.pack('<I', actor))
        u.mem_write(frame-0x3a8, struct.pack('<I', op))
        u.reg_write(UC_X86_REG_ESP, stack); u.reg_write(UC_X86_REG_EBP, frame)
        u.emu_start(0x451680, 0x45ea56, count=1000)
        assert u.reg_read(UC_X86_REG_EIP) == 0x45ea56
        assert u.reg_read(UC_X86_REG_ESP) == stack
        assert bytes(u.mem_read(actor, len(state))) == state, mode
    return dict(result='PASS', cases=256, scope='Full Call1 handler and44ac10 empty chain, all byte modes, nonzero unused operands/flags, no hooks. Nonempty linked actor processing remains unsupported.')

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('exe', type=Path)
    print(json.dumps(check(p.parse_args().exe), indent=2))
