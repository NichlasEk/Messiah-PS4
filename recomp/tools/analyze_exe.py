#!/usr/bin/env python3
"""Analyze MessiahD3D.exe: functions, indirect jumps, switch tables, and coverage."""
import argparse
import collections
import json
import struct
import sys
from pathlib import Path

import capstone
import pefile


def load_pe_image(exe_path: Path):
    pe = pefile.PE(str(exe_path))
    image_base = pe.OPTIONAL_HEADER.ImageBase
    size_of_image = pe.OPTIONAL_HEADER.SizeOfImage
    entry_point = image_base + pe.OPTIONAL_HEADER.AddressOfEntryPoint

    # Build flat virtual memory image
    image = bytearray(size_of_image)
    code_ranges = []
    sections = []
    for s in pe.sections:
        name = s.Name.rstrip(b"\x00").decode("ascii", "replace")
        va = s.VirtualAddress
        data = s.get_data()
        vsize = max(s.Misc_VirtualSize, len(data))
        image[va : va + len(data)] = data
        is_code = bool(s.Characteristics & 0x20000000) or name in (".text", ".m_data")
        sections.append({
            "name": name,
            "va": image_base + va,
            "size": vsize,
            "raw_size": len(data),
            "is_code": is_code,
        })
        if is_code:
            code_ranges.append((image_base + va, image_base + va + len(data)))

    iat = {}
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        dll = entry.dll.decode("ascii")
        for imp in entry.imports:
            name = imp.name.decode("ascii") if imp.name else f"ord#{imp.ordinal}"
            iat[imp.address] = f"{dll}!{name}"

    return {
        "image_base": image_base,
        "size_of_image": size_of_image,
        "entry_point": entry_point,
        "image": bytes(image),
        "code_ranges": code_ranges,
        "sections": sections,
        "iat": iat,
    }


def in_code(addr: int, code_ranges) -> bool:
    for lo, hi in code_ranges:
        if lo <= addr < hi:
            return True
    return False


def read_u32(image: bytes, image_base: int, addr: int):
    off = addr - image_base
    if 0 <= off <= len(image) - 4:
        return struct.unpack_from("<I", image, off)[0]
    return None


def analyze(exe_path: Path):
    info = load_pe_image(exe_path)
    image = info["image"]
    base = info["image_base"]
    code_ranges = info["code_ranges"]
    iat = info["iat"]

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True

    def disasm_one(addr: int):
        off = addr - base
        if off < 0 or off >= len(image):
            return None
        for ins in md.disasm(image[off : off + 16], addr, count=1):
            return ins
        return None

    # Track discovered functions and basic blocks
    funcs = set([info["entry_point"]])
    queue = collections.deque([info["entry_point"]])
    visited_ins = {}  # addr -> ins
    ind_jmps = {}  # addr -> ins_str
    ind_calls = set()
    jump_tables = {}  # jmp_addr -> list of targets
    code_ptrs_from_ins = set()

    # Also find immediate pointers inside code/data later; first do pure recursive descent
    def explore_addr(start: int):
        work = collections.deque([start])
        while work:
            pc = work.popleft()
            while pc not in visited_ins and in_code(pc, code_ranges):
                ins = disasm_one(pc)
                if ins is None:
                    break
                visited_ins[pc] = ins
                mnem = ins.mnemonic
                ops = ins.operands

                # Check immediate operands that look like code pointers (e.g. callbacks, vtables)
                for op in ops:
                    if op.type == capstone.x86.X86_OP_IMM:
                        val = op.imm & 0xFFFFFFFF
                        if in_code(val, code_ranges):
                            code_ptrs_from_ins.add(val)

                # Control flow
                if mnem in ("ret", "retn", "retf", "iret", "ud2"):
                    break
                if mnem == "int3":
                    break
                if mnem == "call":
                    if ops and ops[0].type == capstone.x86.X86_OP_IMM:
                        target = ops[0].imm & 0xFFFFFFFF
                        if in_code(target, code_ranges) and target not in funcs:
                            funcs.add(target)
                            queue.append(target)
                    else:
                        ind_calls.add(pc)
                    pc = ins.address + ins.size
                    continue
                if mnem == "jmp":
                    if ops and ops[0].type == capstone.x86.X86_OP_IMM:
                        target = ops[0].imm & 0xFFFFFFFF
                        if in_code(target, code_ranges):
                            work.append(target)
                    else:
                        ind_jmps[pc] = f"{ins.mnemonic} {ins.op_str}"
                        # Check for IAT thunk: jmp dword ptr [iat_addr]
                        if (
                            ops
                            and ops[0].type == capstone.x86.X86_OP_MEM
                            and ops[0].mem.base == 0
                            and ops[0].mem.index == 0
                            and (ops[0].mem.disp & 0xFFFFFFFF) in iat
                        ):
                            pass
                        # Check for switch table: jmp dword ptr [reg*4 + table_addr]
                        elif (
                            ops
                            and ops[0].type == capstone.x86.X86_OP_MEM
                            and ops[0].mem.scale == 4
                            and ops[0].mem.disp != 0
                        ):
                            tbl = ops[0].mem.disp & 0xFFFFFFFF
                            targets = []
                            for idx in range(256):
                                t = read_u32(image, base, tbl + idx * 4)
                                if t is None or not in_code(t, code_ranges):
                                    break
                                # Stop if we hit an instruction address or padding? Keep checking
                                targets.append(t)
                            if targets:
                                jump_tables[pc] = (tbl, targets)
                                for t in targets:
                                    work.append(t)
                    break
                if mnem.startswith("j") or mnem in ("loop", "loope", "loopne", "jecxz"):
                    if ops and ops[0].type == capstone.x86.X86_OP_IMM:
                        target = ops[0].imm & 0xFFFFFFFF
                        if in_code(target, code_ranges):
                            work.append(target)
                    pc = ins.address + ins.size
                    continue

                pc = ins.address + ins.size

    # Pass 1: Recursive descent from EntryPoint
    while queue:
        f = queue.popleft()
        explore_addr(f)

    pass1_funcs = len(funcs)
    pass1_ins = len(visited_ins)

    # Pass 2: Seed from code pointers found in instructions (callbacks, window procs, etc.)
    # and from 4-byte aligned pointers in .rdata/.data/.data1/_DATA pointing to common prologues
    def looks_like_func_start(addr: int) -> bool:
        if addr in visited_ins:
            return False
        off = addr - base
        if off < 0 or off + 4 > len(image):
            return False
        b0, b1, b2 = image[off], image[off + 1], image[off + 2]
        # Common MSVC6 function prologues:
        # push ebp; mov ebp, esp (55 8b ec)
        # sub esp, imm (83 ec / 81 ec)
        # push ebx/esi/edi/ecx/eax (53/56/57/51/50)
        # mov eax, fs:[0] (64 a1 00 00 00 00)
        # mov eax/ecx/edx, [esp+...] (8b 44 24 / 8b 4c 24 / 8b 54 24)
        # push -1; push imm32 (6a ff 68)
        if (b0 == 0x55 and b1 == 0x8B and b2 == 0xEC):
            return True
        if (b0 == 0x6A and b1 == 0xFF and b2 == 0x68):
            return True
        if (b0 == 0x83 and b1 == 0xEC) or (b0 == 0x81 and b1 == 0xEC):
            return True
        if b0 in (0x51, 0x53, 0x55, 0x56, 0x57) and b1 in (0x53, 0x55, 0x56, 0x57, 0x8B, 0x83, 0x81, 0x33, 0xD9):
            return True
        if b0 == 0x8B and b1 in (0x44, 0x4C, 0x54) and b2 == 0x24:
            return True
        if b0 == 0xA1 or b0 == 0xD9:
            return True
        return False

    for ptr in sorted(code_ptrs_from_ins):
        if ptr not in funcs and looks_like_func_start(ptr):
            funcs.add(ptr)
            queue.append(ptr)

    # Scan data sections for vtable / callback pointers
    for sec in info["sections"]:
        if sec["is_code"] or sec["name"] == ".rsrc":
            continue
        va = sec["va"]
        for off in range(0, sec["raw_size"] - 3, 4):
            val = read_u32(image, base, va + off)
            if val is not None and in_code(val, code_ranges) and val not in funcs:
                if looks_like_func_start(val):
                    funcs.add(val)
                    queue.append(val)

    while queue:
        f = queue.popleft()
        explore_addr(f)

    # Compute coverage
    code_bytes_total = sum(hi - lo for lo, hi in code_ranges)
    covered_bytes = sum(ins.size for ins in visited_ins.values())

    print(f"=== MessiahD3D.exe Analysis ===")
    print(f"EntryPoint:      0x{info['entry_point']:08x}")
    print(f"Code ranges:     {[(hex(a), hex(b)) for a, b in code_ranges]}")
    print(f"Pass 1 (direct): {pass1_funcs} functions, {pass1_ins} instructions")
    print(f"Pass 2 (+ptrs):  {len(funcs)} functions, {len(visited_ins)} instructions")
    print(f"Code coverage:   {covered_bytes}/{code_bytes_total} bytes ({100.0*covered_bytes/code_bytes_total:.1f}%)")
    print(f"Indirect calls:  {len(ind_calls)}")
    print(f"Indirect jmps:   {len(ind_jmps)}")
    print(f"Switch tables:   {len(jump_tables)} (total {sum(len(v[1]) for v in jump_tables.values())} entries)")

    # Show all indirect jumps not IAT thunks
    non_iat_jmps = []
    for addr, text in sorted(ind_jmps.items()):
        ins = visited_ins[addr]
        op0 = ins.operands[0]
        if (
            op0.type == capstone.x86.X86_OP_MEM
            and op0.mem.base == 0
            and op0.mem.index == 0
            and (op0.mem.disp & 0xFFFFFFFF) in iat
        ):
            continue
        tbl_info = jump_tables.get(addr)
        non_iat_jmps.append((addr, text, tbl_info))

    print(f"\nNon-IAT indirect jumps ({len(non_iat_jmps)}):")
    for addr, text, tbl_info in non_iat_jmps[:40]:
        if tbl_info:
            print(f"  0x{addr:08x}: {text}  -> table @ 0x{tbl_info[0]:08x} ({len(tbl_info[1])} entries)")
        else:
            print(f"  0x{addr:08x}: {text}  -> [UNRESOLVED]")
    if len(non_iat_jmps) > 40:
        print(f"  ... and {len(non_iat_jmps) - 40} more")


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("exe", nargs="?", default="media/extracted/app/MessiahD3D.exe")
    args = p.parse_args()
    analyze(Path(args.exe))
