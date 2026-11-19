"""Run the original EXPSet writer and its type-10 polygon-color update."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

def verify(path):
    data = path.read_bytes()
    if hashlib.sha256(data).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    pe = pefile.PE(data=data)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image) + 4095) & ~4095)
    cpu.mem_write(0x400000, image)

    scene=0x10000000
    cpu.mem_map(scene,0x10000)
    mesh,geom,tri,quad,trigger,effect,stack,stop=(scene+i for i in
        (0x100,0x300,0x400,0x500,0x600,0x700,0xf000,0xff00))
    def write(where,fmt,*values):
        cpu.mem_write(where,struct.pack("<"+fmt,*values))
    def run(address,*args):
        write(stack,"I"+"I"*len(args),stop,*[int(arg)&0xffffffff for arg in args])
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.emu_start(address,stop,count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP)==stop
    write(0x5d2594,"I",trigger)
    write(0x5d2598,"I",scene)
    write(trigger+42,"H",0x80)
    write(scene+0x3c,"I",mesh)
    write(mesh+0xd0,"h",51)
    write(mesh+0xdc,"I",geom)
    write(mesh+0xec,"I",effect)
    write(effect,"H",10)
    write(geom+4,"II",2,2)
    write(geom+24,"II",tri,quad)
    expected_third = 0
    for mode,color,third in ((1,0x020202,0),(-1,0x00ff00,7),(1,-3,-1)):
        run(0x44d2d0,0,51,mode,color,third)
        if third >= 0:
            expected_third = third
        assert struct.unpack("<iii",cpu.mem_read(effect+12,12))==(1,color,expected_third)
        run(0x4c4eb0,0,mesh,0,effect)
        rgb=(color&0xffffff).to_bytes(3,"big")
        for start,stride,corners in ((tri,55,3),(quad,68,4)):
            for i in range(2):
                assert bytes(cpu.mem_read(start+i*stride+corners*2,corners*3))==rgb*corners
    # For animated materials the writer resolves the signed texture index in
    # the effect polygon, writes a 16-bit display frame, then expands its clock.
    polygon, textures = scene + 0x800, scene + 0x1000
    write(effect+4,"I",polygon)
    write(polygon+0x34,"h",13)
    write(0x714518,"I",textures)
    for kind in (1,17):
        write(effect,"H",kind)
        for start,loop,end in ((65,107,128),(0,3,9),(8,-1,-1)):
            run(0x44d2d0,0,51,start,loop,end)
            phase,first,last = struct.unpack("<Iii",cpu.mem_read(effect+12,12))
            assert phase==start<<16
            assert (first,last)==((3,9) if loop<0 else (loop,end))
            assert struct.unpack("<H",cpu.mem_read(textures+13*50+42,2))[0]==start
    for kind in (2,3,4,7,19,20,23,24):
        write(effect,"H",kind)
        run(0x44d2d0,0,51,0,600,0)
        assert struct.unpack("<iii",cpu.mem_read(effect+12,12))==(0,600,0)
        run(0x44d2d0,0,51,2,-9,-1)
        expected=(2,-9,-1) if kind in (23,24) else (2,-9 if kind==19 else 600,0)
        assert struct.unpack("<iii",cpu.mem_read(effect+12,12))==expected
    # Allocate one 36-byte effect record for each first-seen kind. Point the
    # allocator at a fresh block on each call, even when the PC skips allocation.
    allocator = scene + 0x2000
    write(0x4fda64, "I", allocator)
    cpu.mem_write(allocator, b"\xa1"+struct.pack("<I",allocator+8)+b"\xc3")
    def word(address):
        return struct.unpack("<I", cpu.mem_read(address, 4))[0]

    for kinds in ((6,)*12+(10,)*4, (10,6,10), (17,1,6,17,10,1)):
        write(mesh+0xec,"I",0)
        first_material = {}
        for index, kind in enumerate(kinds):
            material = scene + 0x3000 + index*56
            block = scene + 0x5000 + index*36
            write(allocator+8,"I",block)
            write(material+0x34, "HB", index, kind)
            run(0x4c85d0, mesh, material, 0)
            first_material.setdefault(kind, material)
            record = word(mesh+0xec)
            for expected in reversed(first_material):
                assert struct.unpack("<H",cpu.mem_read(record,2))[0] == expected
                assert word(record+4) == first_material[expected]
                record = word(record+32)
            assert record == 0
    print("PASS original ordered mesh effects, including repeated kinds and City1 platform mesh")
    print("PASS original EXPSet signed parameter handling for eight additional types")
    print("PASS original animated material types 1 and 17, immediate frame and retained loop bounds")
    print("PASS original type-10 writes and all RGB corners of two triangles and two quads")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    verify(parser.parse_args().executable)
