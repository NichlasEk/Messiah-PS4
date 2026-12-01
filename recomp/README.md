# Messiah Static Recompilation (`recomp/`)

Static x86-32 → C99 recompilation of **Messiah (`MessiahD3D.exe`)** targeting Linux x86-64 (development/verification) and PS4 (OpenOrbis + Vulkan/OpenGNM).

## Architecture

1. **Lifter (`tools/lift_x86.py`)**
   - Reads the user's local `MessiahD3D.exe` (never committed).
   - Performs recursive-descent disassembly with Capstone, recovers switch tables and function pointers, and emits sharded C99 source into `generated/` (gitignored).
2. **CPU & Memory Runtime (`runtime/`)**
   - `recomp_cpu.h`: Flat 32-bit virtual memory arena (`mem_base + uint32_t ea`), GPR/EFLAGS, x87 FPU stack (`double`), `fs:[0]` SEH slot.
   - `recomp_runtime.c`: PE32 loader into the arena, IAT/COM trampoline dispatch, binary-search function dispatch table.
   - `recomp_win32.c`: Win32 / DirectDraw 7 / Direct3D 7 / DirectInput 7 / Audio shims.
3. **Verification (`tools/test_lifter_unicorn.py`)**
   - Compares lifted C99 semantics against Unicorn x86-32 execution (ALU, flags, x87 FPU).

## Build & Run (Linux)

```sh
# 1. Verify lifter semantics against Unicorn
.tools/vm-oracle/bin/python recomp/tools/test_lifter_unicorn.py

# 2. Lift MessiahD3D.exe into C99
.tools/vm-oracle/bin/python recomp/tools/lift_x86.py media/extracted/app/MessiahD3D.exe -o recomp/generated -j 16

# 3. Compile & run (interactive SDL2 + OpenGL window)
cmake -S recomp -B recomp/build -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build recomp/build -j$(nproc)
recomp/build/messiah_recomp media/extracted/app/MessiahD3D.exe

# Optional headless screenshot capture
RECOMP_AUTO_START=1 recomp/build/messiah_recomp media/extracted/app/MessiahD3D.exe \
  --headless --screenshot recomp/build/city1_3d.ppm --frames 450
```
