"""Compare owned scene lookup with complete original47de40/47dde0."""
import argparse,ctypes as c,hashlib,json,random,struct
from pathlib import Path
from check_scn import Initial
class Registry(c.Structure):
    _fields_=[('entries',c.POINTER(Initial)),('count',c.c_size_t),('head',c.c_size_t),('budget',c.c_size_t)]
def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EAX,UC_X86_REG_EIP
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;u.mem_map(base,65536);query=base+8192;stack=base+32768;stop=stack+4096
    fn=c.CDLL(str(library.resolve())).messiah_scn_lookup;fn.argtypes=[c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(c.c_uint32)]
    corpus=[]
    for p in sorted(root.iterdir()):
        if p.suffix.lower()!='.scn':continue
        data=p.read_bytes();corpus.append([data[12+i*36:28+i*36].split(b'\0')[0] for i in range(struct.unpack_from('<H',data)[0])])
    rng=random.Random(47);cases=matches=0
    for case in range(4096):
        names=corpus[case%len(corpus)] if case%2 else [rng.choice([b'ROOM.3dx',b'ROOM.other',b'room.3dx',b'.hidden',b'',b'A',b'A.B',b'AB',b'A..C']) for _ in range(rng.randrange(16))]
        entries=(Initial*len(names))();order=list(range(len(names)));rng.shuffle(order)
        for ordinal,i in enumerate(order):
            nxt=order[ordinal+1] if ordinal+1<len(order) else None
            entry=entries[i];entry.entry.filename=names[i];entry.entry.id=rng.randrange(65536);entry.next=nxt if nxt is not None else c.c_size_t(-1).value
            entry.entry.enabled=rng.randrange(2);entry.loaded=rng.randrange(2)
            original=bytearray(36);original[4:4+len(names[i])]=names[i];original[22]=entry.entry.enabled;original[23]=entry.loaded;struct.pack_into('<I',original,32,base+nxt*36 if nxt is not None else 0)
            u.mem_write(base+i*36,bytes(original))
        name=rng.choice(names) if names else b'absent'
        if case%6==0:name=name.split(b'.')[0]
        elif case%6==1:name=name.split(b'.')[0]+b'.ignored'
        elif case%6==2:name=name.swapcase()
        elif case%6==3:name=b'unknown'
        u.mem_write(query,name+b'\0');u.mem_write(0x715320,struct.pack('<I',base+order[0]*36 if order else 0));u.mem_write(stack,struct.pack('<2I',stop,query));u.reg_write(UC_X86_REG_ESP,stack)
        u.emu_start(0x47de40,stop,count=20000);assert u.reg_read(UC_X86_REG_EIP)==stop
        address=u.reg_read(UC_X86_REG_EAX);expected=(address-base)//36+1 if address else 0
        registry=Registry(entries,len(names),order[0] if order else c.c_size_t(-1).value,len(names));out=c.c_uint32(999);source=c.create_string_buffer(name)
        assert not fn(c.byref(registry),source,len(name),c.byref(out));assert out.value==expected,(case,name,out.value,expected)
        matches+=bool(expected);cases+=1
    return dict(result='PASS',cases=cases,matches=matches,scn_files=len(corpus),scope='Full47de40/47dde0 without hooks. Real scene names and synthetic duplicates, reordered links, case/suffix/empty-name variants; disabled/unloaded entries remain eligible. No scene activation.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
