"""Compare the native membership query with the full original x86 4cf800 call."""
import argparse
import ctypes as c
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

Vec = c.c_float * 3

class Node(c.Structure):
    _fields_ = [("position", Vec), ("radius", c.c_uint16), ("flags", c.c_uint8),
                ("occupancy", c.c_uint8), ("first", c.c_size_t), ("count", c.c_size_t)]

class Group(c.Structure):
    _fields_ = [("mask", c.c_uint32), ("script", c.c_uint16), ("flags", c.c_uint16),
                ("root", c.c_size_t)]

class Graph(c.Structure):
    _fields_ = [("groups", c.POINTER(Group)), ("group_count", c.c_size_t),
                ("nodes", c.POINTER(Node)), ("node_count", c.c_size_t),
                ("links", c.POINTER(c.c_size_t)), ("link_count", c.c_size_t),
                ("values", c.c_void_p)]

def verify(executable, library):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    image = pefile.PE(data=raw).get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, image)
    scene = 0x10000000
    cpu.mem_map(scene, 0x10000)
    header, group, nodes, pos, links, stack, stop = (scene + n for n in
        (0x100, 0x200, 0x300, 0x400, 0x500, 0xf000, 0xff00))
    def write(addr, fmt, *args):
        cpu.mem_write(addr, struct.pack("<"+fmt, *args))
    write(scene+0x1c, "I", header)
    write(header+0x24, "H", 1)
    write(header+0x50, "I", group)
    write(group, "H", 2)
    write(group+12, "I", nodes)
    native = c.CDLL(str(library.resolve())).messiah_ai_navigation_contains
    native.argtypes = [c.POINTER(Graph), c.POINTER(c.c_float), c.c_uint32]
    points = [(0,0,0), (0,2,0), (0,2.001,0), (5,0,0), (5,0,3), (5,3.001,0),
              (11,0,0), (10,4,0), (-3,0,0), (10,0,5)]
    node_array = (Node*2)(Node(Vec(0,0,0),2,0,0,0,1), Node(Vec(10,0,0),4,0,0,1,1))
    for i, node in enumerate(node_array):
        where = nodes+28*i
        write(where, "fffH", *node.position, node.radius)
        write(where+18, "B", 1)
        write(where+20, "I", links+4*i)
        write(links+4*i, "I", nodes+28*(1-i))
    group_value = Group()
    graph = Graph(c.pointer(group_value),1,node_array,2,(c.c_size_t*2)(1,0),2,None)
    cases = 0
    for group_mask in (1,3,0xffffffff):
        for flags in (0,1):
            group_value.mask, group_value.flags = group_mask, flags
            write(group+4,"IH",group_mask,flags)
            for mask in (0,1,2,4,0xffffffff):
                for point in points:
                    write(pos,"fff",*point)
                    write(stack,"IIII",stop,scene,pos,mask)
                    cpu.reg_write(UC_X86_REG_ESP,stack)
                    cpu.emu_start(0x4cf800, stop, count=10000)
                    assert cpu.reg_read(UC_X86_REG_EIP)==stop
                    outside = cpu.reg_read(UC_X86_REG_EAX)
                    result = native(c.byref(graph),Vec(*point),mask)
                    assert outside in (0,1) and result==1-outside,(group_mask,flags,mask,point,result,outside)
                    cases += 1
    print(f"PASS original path membership: {cases} class, group, node, corridor and cycle cases")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    parser.add_argument("library",type=Path)
    args=parser.parse_args()
    verify(args.executable,args.library)
