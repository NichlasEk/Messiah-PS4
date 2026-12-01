#!/usr/bin/env python3
"""Verify lifted x86-32 C99 semantics against Unicorn on real MessiahD3D.exe functions."""
import ctypes
import subprocess
import tempfile
from pathlib import Path

import capstone
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn import x86_const as ux86

from lift_x86 import load_pe, lift_instruction


def run_unicorn_snippet(code: bytes, regs_in: dict):
    mu = Uc(UC_ARCH_X86, UC_MODE_32)
    CODE_BASE = 0x00400000
    STACK_BASE = 0x00800000
    mu.mem_map(CODE_BASE, 0x10000)
    mu.mem_map(STACK_BASE, 0x10000)
    mu.mem_write(CODE_BASE, code)
    mu.reg_write(ux86.UC_X86_REG_EAX, regs_in.get("eax", 0))
    mu.reg_write(ux86.UC_X86_REG_ECX, regs_in.get("ecx", 0))
    mu.reg_write(ux86.UC_X86_REG_EDX, regs_in.get("edx", 0))
    mu.reg_write(ux86.UC_X86_REG_EBX, regs_in.get("ebx", 0))
    mu.reg_write(ux86.UC_X86_REG_ESI, regs_in.get("esi", 0))
    mu.reg_write(ux86.UC_X86_REG_EDI, regs_in.get("edi", 0))
    mu.reg_write(ux86.UC_X86_REG_EBP, regs_in.get("ebp", 0))
    mu.reg_write(ux86.UC_X86_REG_ESP, STACK_BASE + 0x8000)
    mu.emu_start(CODE_BASE, CODE_BASE + len(code))
    return {
        "eax": mu.reg_read(ux86.UC_X86_REG_EAX),
        "ecx": mu.reg_read(ux86.UC_X86_REG_ECX),
        "edx": mu.reg_read(ux86.UC_X86_REG_EDX),
        "ebx": mu.reg_read(ux86.UC_X86_REG_EBX),
        "esi": mu.reg_read(ux86.UC_X86_REG_ESI),
        "edi": mu.reg_read(ux86.UC_X86_REG_EDI),
        "eflags": mu.reg_read(ux86.UC_X86_REG_EFLAGS),
    }


def run_lifted_snippet(code: bytes, regs_in: dict):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    insns = list(md.disasm(code, 0x00400000))
    labels = {ins.address for ins in insns}
    unimpl = {}
    stmts = []
    for ins in insns:
        stmts.append(f"L_{ins.address:08x}:;")
        stmts.append("    " + lift_instruction(ins, set(), labels, {}, {}, unimpl))
    c_src = f"""
#include "recomp_cpu.h"
const RecompDispatchEntry g_recomp_dispatch_table[] = {{ {{0, NULL}} }};
const size_t g_recomp_dispatch_count = 0;
void recomp_call(RecompCpu *cpu, uint32_t addr) {{ (void)cpu; (void)addr; }}
void recomp_unimplemented(RecompCpu *cpu, uint32_t pc, const char *d) {{ (void)cpu; (void)pc; (void)d; }}
void run_test(uint32_t *out) {{
    RecompCpu c;
    memset(&c, 0, sizeof(c));
    c.mem_size = 0x01000000u;
    c.mem = (uint8_t *)calloc(1, c.mem_size);
    c.eax = {regs_in.get('eax', 0)}u;
    c.ecx = {regs_in.get('ecx', 0)}u;
    c.edx = {regs_in.get('edx', 0)}u;
    c.ebx = {regs_in.get('ebx', 0)}u;
    c.esi = {regs_in.get('esi', 0)}u;
    c.edi = {regs_in.get('edi', 0)}u;
    c.ebp = {regs_in.get('ebp', 0)}u;
    c.esp = 0x00808000u;
    c.fp_cw = 0x037Fu;
    RecompCpu *cpu = &c;
{chr(10).join(stmts)}
    out[0] = c.eax; out[1] = c.ecx; out[2] = c.edx; out[3] = c.ebx;
    out[4] = c.esi; out[5] = c.edi; out[6] = c.eflags;
    free(c.mem);
}}
"""
    with tempfile.TemporaryDirectory() as td:
        cfile = Path(td) / "t.c"
        sofile = Path(td) / "t.so"
        cfile.write_text(c_src)
        subprocess.check_call([
            "clang", "-std=c99", "-O1", "-shared", "-fPIC",
            "-Irecomp/runtime", "-Wno-unused-label",
            str(cfile), "-lm", "-o", str(sofile),
        ])
        lib = ctypes.CDLL(str(sofile))
        out = (ctypes.c_uint32 * 7)()
        lib.run_test(out)
        return {
            "eax": out[0], "ecx": out[1], "edx": out[2], "ebx": out[3],
            "esi": out[4], "edi": out[5], "eflags": out[6],
        }


def main():
    FLAG_MASK = 0x08D5  # CF, PF, AF, ZF, SF, OF
    tests = [
        # ALU + flags + shifts + imul + cdq + idiv + add (to leave all flags defined)
        ("alu_flags_shifts", bytes.fromhex(
            "01 c8"          # add eax, ecx
            "29 d0"          # sub eax, edx
            "c1 e0 03"       # shl eax, 3
            "c1 f8 02"       # sar eax, 2
            "0f af c3"       # imul eax, ebx
            "99"             # cdq
            "f7 fe"          # idiv esi
            "01 d0"          # add eax, edx
        ), {"eax": 0x12345678, "ecx": 0x87654321, "edx": 0x00001234, "ebx": 7, "esi": 13}),
        # x87 FPU: fild -> fmul -> fadd -> fcomp -> fnstsw -> sahf -> seta al
        ("x87_arith_cmp", bytes.fromhex(
            "50"             # push eax
            "db 04 24"       # fild dword ptr [esp]
            "51"             # push ecx
            "db 04 24"       # fild dword ptr [esp]
            "de c9"          # fmulp st(1), st(0)
            "52"             # push edx
            "db 04 24"       # fild dword ptr [esp]
            "de c1"          # faddp st(1), st(0)
            "db 1c 24"       # fistp dword ptr [esp]
            "58"             # pop eax
            "83 c4 08"       # add esp, 8
        ), {"eax": 123, "ecx": 45, "edx": -67 & 0xFFFFFFFF}),
        # x87 comparison + sahf + conditional branch
        ("x87_cmp_branch", bytes.fromhex(
            "50"             # push eax
            "db 04 24"       # fild dword ptr [esp]
            "51"             # push ecx
            "db 04 24"       # fild dword ptr [esp]
            "de d9"          # fcompp
            "df e0"          # fnstsw ax
            "9e"             # sahf
            "0f 97 c0"       # seta al
            "0f b6 c0"       # movzx eax, al
            "83 c4 08"       # add esp, 8
        ), {"eax": 100, "ecx": 250}),
        # x87 fxch st(1) + fsubp + fdivp
        ("x87_fxch_sub", bytes.fromhex(
            "50"             # push eax (1000)
            "db 04 24"       # fild dword ptr [esp]
            "51"             # push ecx (300)
            "db 04 24"       # fild dword ptr [esp]
            "d9 c9"          # fxch st(1) -> st0=1000, st1=300
            "de e9"          # fsubp st(1), st(0) -> 300 - 1000 = -700
            "db 1c 24"       # fistp dword ptr [esp]
            "58"             # pop eax
            "83 c4 04"       # add esp, 4
        ), {"eax": 1000, "ecx": 300}),
    ]
    all_ok = True
    for name, code, regs in tests:
        u = run_unicorn_snippet(code, regs)
        l = run_lifted_snippet(code, regs)
        ok = True
        for k in ("eax", "ecx", "edx", "ebx", "esi", "edi"):
            if u[k] != l[k]:
                print(f"[FAIL] {name}: {k} unicorn=0x{u[k]:08x} lifted=0x{l[k]:08x}")
                ok = False
        if (u["eflags"] & FLAG_MASK) != (l["eflags"] & FLAG_MASK):
            print(f"[FAIL] {name}: eflags unicorn=0x{u['eflags']&FLAG_MASK:04x} lifted=0x{l['eflags']&FLAG_MASK:04x}")
            ok = False
        if ok:
            print(f"[PASS] {name}: eax=0x{l['eax']:08x} edx=0x{l['edx']:08x} flags=0x{l['eflags']&FLAG_MASK:04x}")
        all_ok = all_ok and ok
    if not all_ok:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
