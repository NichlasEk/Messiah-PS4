"""Compare static object draw exclusion against original47ae2e, no hooks.

Tests only the exclusion gate, not preceding runtime eligibility/visibility.
"""
import argparse, ctypes as c, hashlib, json, random, struct
from pathlib import Path
from native_assets import Mesh, View

def check(exe, library):
    import pefile
    from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
    from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP
    raw = exe.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == '4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1'
    pe = pefile.PE(data=raw)
    data = pe.get_memory_mapped_image()
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(data)+4095)&~4095)
    u.mem_write(pe.OPTIONAL_HEADER.ImageBase, data)
    fn = c.CDLL(str(library.resolve())).messiah_3dx_mesh_drawable
    fn.argtypes = [c.POINTER(View), c.c_uint32]
    obj = c.create_string_buffer(208)
    meshes = (Mesh*1)()
    view = View(data=c.addressof(obj), size=208, mesh_count=1, meshes=meshes)
    rng = random.Random(0x47ae2e)
    for i in range(65536):
        flags = i | (rng.randrange(65536)<<16)
        struct.pack_into('<I', obj, 204, flags)
        u.reg_write(UC_X86_REG_EAX, flags)
        u.emu_start(0x47ae2e, 0x47af20, count=2)
        pc = u.reg_read(UC_X86_REG_EIP)
        assert pc in (0x47ae39, 0x47af20)
        assert fn(c.byref(view), 0) == (pc == 0x47ae39)
    assert fn(c.byref(view), 1) == -1
    view.size = 207
    assert fn(c.byref(view), 0) == -1
    return {'result':'PASS', 'cases':65536,
            'scope':'Original47ae2e test/jne exclusion, all low16 flag combinations with random high16. No hooks. Not whole visibility or rendering.'}

if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('exe',type=Path);p.add_argument('library',type=Path)
    a=p.parse_args();print(json.dumps(check(a.exe,a.library),indent=2))
