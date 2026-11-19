"""Rebuild a missing high-quality DCR material cache using the installed PC converter."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def convert(executable, geometry):
    raw = executable.read_bytes()
    if hashlib.sha256(raw).hexdigest() != "4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1":
        raise ValueError("unsupported reference executable")
    data = geometry.read_bytes()
    if len(data) < 40 or not 1 <= data[0] <= 16 or geometry.suffix.lower() != ".dcr":
        raise ValueError("expected a DCR with one to sixteen texture parts")
    basename = geometry.name.encode("ascii")
    if len(basename) > 120:
        raise ValueError("model filename exceeds the converter buffer")
    pe = pefile.PE(data=raw)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, (len(image)+4095) & ~4095)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, image)
    base, capacity = 0x10000000, 128 << 20
    cpu.mem_map(base, capacity)
    model, options, name, stack = base, base+65536, base+69632, base+135168
    stop, heap = stack+4096, stack+8192
    output = bytearray()
    sources = {}
    for path in geometry.parent.iterdir():
        if path.stem.lower() == geometry.stem.lower() and path.suffix[1:].isdigit():
            key = path.name.lower()
            if key in sources:
                raise ValueError(f"ambiguous source image {key}")
            sources[key] = path

    def word(address):
        return struct.unpack("<I", cpu.mem_read(address, 4))[0]

    def store(address, *values):
        cpu.mem_write(address, struct.pack(f"<{len(values)}I", *values))

    def filename(address):
        return bytes(cpu.mem_read(address, 256)).split(bytes(1))[0].decode("ascii").lower()

    def allocate(size):
        nonlocal heap
        address = heap
        heap += (size+15) & ~15
        if heap > base+capacity:
            raise MemoryError("original converter exceeded its work area")
        return address

    def service(uc, address, size, kind):
        sp = uc.reg_read(UC_X86_REG_ESP)
        value = 0
        if kind == "alloc":
            value = allocate(word(sp+4))
        elif kind == "load":
            path = sources[filename(word(sp+4))]
            size = path.stat().st_size
            if not 18 <= size <= 16 << 20:
                raise ValueError(f"unexpected numbered image size for {path.name}")
            value = allocate(size)
            cpu.mem_write(value, path.read_bytes())
        elif kind == "open":
            if filename(word(sp+4)) != geometry.stem.lower()+".000max":
                raise ValueError("unexpected output filename")
            value = 1
        elif kind == "write":
            size = word(sp+12)
            if word(sp+4) != 1 or len(output)+size > 32 << 20:
                raise ValueError("invalid material cache write")
            output.extend(uc.mem_read(word(sp+8), size))
            value = size
        uc.reg_write(UC_X86_REG_EAX, value)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, word(sp))

    services = ("alloc", "free", "load", "exists", "open", "close", None, "write")
    for index, kind in enumerate(services):
        if kind:
            address = stop+16*(index+1)
            store(0x5d31c0+4*index, address)
            cpu.hook_add(UC_HOOK_CODE, service, kind, begin=address, end=address)
    for address, kind in ((0x4dcc15, "alloc"), (0x4dcc89, "free")):
        cpu.hook_add(UC_HOOK_CODE, service, kind, begin=address, end=address)
    # Original startup at 47243d/47244b installs quantization and resizing.
    store(0x5d31ac, 0x423650)
    store(0x5d31a0, 0x465c70)
    cpu.mem_write(model, data[:40])
    for index in range(data[0]):
        store(model+40+4*index, model+0x1000+64*index)
    cpu.mem_write(options, struct.pack("<7H", 0x256, 8, 256, 256, 0, 0, 1))
    cpu.mem_write(name, basename+bytes(1))
    store(stack, stop, name, model, options)
    cpu.reg_write(UC_X86_REG_ESP, stack)
    cpu.emu_start(0x4688d0, stop, count=500000000)
    if cpu.reg_read(UC_X86_REG_EIP) != stop or len(output) < 1024:
        raise RuntimeError("original material conversion did not finish")
    return output


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("geometry", type=Path)
    parser.add_argument("output", type=Path, help="new cache file in a staging directory")
    args = parser.parse_args()
    result = convert(args.executable, args.geometry)
    with args.output.open("xb") as dest:
        dest.write(result)
    print(f"{len(result)} bytes, SHA-256 {hashlib.sha256(result).hexdigest()}")
