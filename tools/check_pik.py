"""Compare PIK frames to original row decompressor42b595..42b633."""
import argparse,ctypes as c,hashlib,json,struct
from pathlib import Path

def check(root,exe,library):
    import pefile
    from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_READ
    from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EDI,UC_X86_REG_EIP,UC_X86_REG_EBX,UC_X86_REG_EDX
    raw=exe.read_bytes();assert hashlib.sha256(raw).hexdigest()=='4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();u=Uc(UC_ARCH_X86,UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase,(len(image)+4095)&~4095);u.mem_write(pe.OPTIONAL_HEADER.ImageBase,image)
    base=0x10000000;out=base+0x100000;stack=base+0x200000;u.mem_map(base,0x300000)
    class Info(c.Structure):_fields_=[('frames',c.c_uint32),('width',c.c_uint32),('height',c.c_uint32)]
    fn=c.CDLL(str(library.resolve())).messiah_pik_frame
    fn.argtypes=[c.c_void_p,c.c_size_t,c.c_size_t,c.c_void_p,c.c_size_t,c.POINTER(Info)]
    overreads=[];file_end=base
    def read_hook(uc,access,address,size,value,unused):
        if base<=address<out and address+size>file_end:overreads.append(address-base)
    u.hook_add(UC_HOOK_MEM_READ,read_hook)
    rejected=[]
    files=sorted(p for p in root.rglob('*') if p.suffix.lower()=='.pik');frames=0;pixels=0
    # Synthetic repeat-128, literal and zero controls also exercise untouched rows.
    samples=[(str(p.relative_to(root)),p.read_bytes()) for p in files]
    samples += [('synthetic-repeat',struct.pack('<4Ih',1,128,2,18,0)+bytes([128,17,128,23])),
                ('synthetic-crossrow',struct.pack('<4Ih',1,4,2,18,0)+bytes([250,11,0])),
                ('synthetic-zero',struct.pack('<4Ih',1,4,3,18,0)+bytes([2,11,12,0]))]
    for name,data in samples:
        n,w,h,start=struct.unpack_from('<4I',data);assert len(data)<0x100000 and w*h<0x100000
        u.mem_write(base,bytes(0x100000));u.mem_write(base,data);file_end=base+len(data);src=c.create_string_buffer(data)
        for frame in range(n):
            initial=bytes([0xA5])*(w*h);u.mem_write(out,initial)
            at=start+struct.unpack_from('<h',data,16+2*frame)[0]
            u.mem_write(stack,bytes(256))
            for offset,value in [(0x7c,base+at),(0x80,w),(0x84,0)]:u.mem_write(stack+offset,struct.pack('<I',value))
            u.reg_write(UC_X86_REG_ESP,stack);u.reg_write(UC_X86_REG_EBP,base);u.reg_write(UC_X86_REG_EDI,out)
            overreads.clear()
            u.emu_start(0x42b595,0x42b633,count=10000000)
            assert u.reg_read(UC_X86_REG_EIP)==0x42b633,(name,frame)
            dest=c.create_string_buffer(initial);info=Info()
            
            rc=fn(src,len(data),frame,dest,w*h,c.byref(info))
            if rc:
                assert overreads,(name,frame,'unexpected native rejection')
                assert dest.raw[:w*h]==initial and bytes(info)==bytes(c.sizeof(Info))
                rejected.append(dict(file=name,frame=frame,first_original_overread=overreads[0]))
                continue
            assert not overreads,(name,frame,'original out-of-bounds read')
            assert (info.frames,info.width,info.height)==(n,w,h)
            assert dest.raw[:w*h]==bytes(u.mem_read(out,w*h)),(name,frame)
            frames+=1;pixels+=w*h
        before=bytes(info);old=dest.raw
        assert fn(src,len(data),n,dest,w*h,c.byref(info))==-1
        assert bytes(info)==before and dest.raw==old
    return dict(result='PASS',files=len(files),frames=frames,pixels=pixels,rejected=rejected,scope='All accepted supplied PIK frames plus repeat128/cross-row/zero synthetic cases; rejected files require an observed original read beyond EOF vs original42b595..42b633 with read-only memory observation. Byte samples only; no palette, atlas placement, GPU upload or particles.')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('root',type=Path);p.add_argument('exe',type=Path);p.add_argument('library',type=Path);a=p.parse_args();print(json.dumps(check(a.root,a.exe,a.library),indent=2))
