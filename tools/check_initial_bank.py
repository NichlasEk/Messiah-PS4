"""Audit original463eb0 startup and in-game bank ordering; external services are hooked.

Verifies state publication, purge/refresh order, audio bracket, normal-memory
budget and cleared request. Exercises startup and deferred switches in both directions. External services are stubbed.
"""
import argparse,hashlib,json,struct
from pathlib import Path

def check(exe):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image()
    u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);events=[]
    def put(a,n):u.mem_write(a,struct.pack('<I',n&0xffffffff))
    def word(a):return struct.unpack('<I',u.mem_read(a,4))[0]
    def hook(uc,address,size,unused):
        sp=uc.reg_read(UC_X86_REG_ESP)
        if address==0x4b99c0:
            assert word(0x5d44d8)==previous and word(0x4f8958)==requested
            assert bytes(uc.mem_read(address,1))==b"\xc3"
            events.append((hex(address),previous))
            return  # Let the original statistics stub return.
        if address in (0x47fd40,0x47f7e0,0x415f60,0x478670):
            assert word(0x5d44d8)==requested and word(0x4f8958)==requested
            events.append((hex(address),word(sp+8) if address==0x478670 else word(sp+4) if address!=0x47fd40 else 0))
        uc.reg_write(UC_X86_REG_EAX,0)
        uc.reg_write(UC_X86_REG_EIP,word(sp));uc.reg_write(UC_X86_REG_ESP,sp+4)
    for address in (0x4dcb30,0x424660,0x4b99c0,0x47fd40,0x47f7e0,0x415f60,0x478670):
        u.hook_add(UC_HOOK_CODE,hook,begin=address,end=address)
    for address,value in ((0x4f8958,1),(0x5d44d8,0),(0x4fdb50,0),(0x4eab24,1),(0x715384,0),(0x4f173c,0x3f800000)):
        put(address,value)
    previous,requested=0,1
    stack=base+60000;stop=base+64000;put(stack,stop);u.reg_write(UC_X86_REG_ESP,stack)
    u.emu_start(0x463eb0,stop,count=10000)
    assert u.reg_read(UC_X86_REG_EIP)==stop
    assert [a for a,b in events]==['0x47fd40','0x47f7e0','0x415f60','0x478670','0x415f60']
    assert events[1][1]==0x3f800000 and events[2][1]==0 and events[3][1]==0x1e00000
    assert word(0x5d44d8)==1 and word(0x4f8958)==0xffffffff
    initial_events=events.copy()
    switches=[]
    for previous,requested in ((1,2),(2,1)):
        events.clear()
        put(0x4f8958,requested)
        uc_stack=base+60000
        u.reg_write(UC_X86_REG_ESP,uc_stack)
        u.emu_start(0x4640f6,0x464105,count=10000)
        assert u.reg_read(UC_X86_REG_EIP)==0x464105
        assert word(0x5d44d8)==requested and word(0x4f8958)==0xffffffff
        assert events==[(hex(0x4b99c0),previous),*initial_events]
        switches.append(dict(previous=previous,current=requested,events=events.copy()))
    imports={item.address:item.name.decode() for module in pe.DIRECTORY_ENTRY_IMPORT for item in module.imports if item.name}
    return {'result':'PASS','events':initial_events,'switches':switches,'current_bank':1,'request':-1,
        'volume_imports':[imports.get(a) for a in (0x4e827c,0x4e8280)],'scope':__doc__}
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('exe',type=Path);a=p.parse_args()
    print(json.dumps(check(a.exe),indent=2))
