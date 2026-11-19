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
    # Positive-ID equipment with a live script. Record the four subordinate
    # calls independently from the parent loop's real flag and clock changes.
    from unicorn import UC_HOOK_CODE
    child, sibling, program, stop = actor+0x300, actor+0x600, actor+0x900, actor+0xf000
    visits = []
    def service(cpu, address, size, unused):
        esp = cpu.reg_read(UC_X86_REG_ESP)
        ret, target = struct.unpack('<II', cpu.mem_read(esp,8))
        visits.append((address,target))
        cpu.reg_write(UC_X86_REG_ESP,esp+4)
        cpu.reg_write(UC_X86_REG_EIP,ret)
    stages = (0x461460,0x447db0,0x447870,0x4492d0)
    for stage in stages:
        u.hook_add(UC_HOOK_CODE,service,begin=stage,end=stage)
    for root_flags in (0x1200,0x20000,0x180000):
        for scripted in (False,True):
            visits.clear()
            u.mem_write(actor,bytes(0x900))
            u.mem_write(actor+8,struct.pack('<I',root_flags))
            u.mem_write(actor+0x188,struct.pack('<I',0x105))
            u.mem_write(actor+0x230,struct.pack('<I',child))
            u.mem_write(child+0x230,struct.pack('<I',sibling))
            for at in (child,sibling):
                u.mem_write(at+8,struct.pack('<I',0x20101))
                u.mem_write(at+16,struct.pack('<I',program))
                u.mem_write(at+0x21c,struct.pack('<I',program if scripted else 0))
            u.mem_write(stack,struct.pack('<III',stop,actor,0))
            u.reg_write(UC_X86_REG_ESP,stack)
            u.emu_start(0x44ac10,stop,count=1500)
            assert u.reg_read(UC_X86_REG_EIP)==stop
            assert visits==([(stage,at) for at in (child,sibling) for stage in stages] if scripted else [])
            for at in (child,sibling):
                flags=(0x20101 & 0x1afa0700) | root_flags
                flags=(flags & ~0x20000) | (root_flags & 0x20000)
                assert struct.unpack('<I',u.mem_read(at+8,4))[0]==(flags | (0x08000000 if scripted else 0))
                assert struct.unpack('<I',u.mem_read(at+0x188,4))[0]==0x105
                assert struct.unpack('<H',u.mem_read(at+0x214,2))[0]==int(scripted)
                assert struct.unpack('<I',u.mem_read(at+0x190,4))[0]==int(scripted)
    return dict(linked_mode_zero_cases=6,result='PASS', cases=256, scope='Full Call1 handler and44ac10 empty chain, all byte modes, nonzero unused operands/flags, no hooks. Also 6 two-child mode-zero cases using instrumented child services: call order, flag propagation and counters.')

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('exe', type=Path)
    print(json.dumps(check(p.parse_args().exe), indent=2))
