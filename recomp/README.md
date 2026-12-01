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

## Build & Install (PS4)

Requires OpenOrbis PS4 Toolchain (`OO_PS4_TOOLCHAIN`) and `libvulkan_ps4` (Vulkan/OpenGNM).

```sh
# 1. Cross-compile PS4 ELF + eboot.bin (requires recomp/generated from step 2 above)
bash recomp/tools/build-ps4.sh

# 2. Package minimal fPKG (~25 MB, no copyrighted game assets)
python3 recomp/tools/package-ps4.py
# Output: recomp/build-ps4/dist/Messiah-PS4-NoData.pkg
```

### Installing on PS4
1. Copy your own legal copy of Messiah's game files (`MessiahD3D.exe`, `pc/`, `Music/`, etc.) to `/data/messiah/` on the PS4 via FTP.
2. Install `Messiah-PS4-NoData.pkg` via GoldHEN Package Installer.
3. Optional debug logging: create an empty `/data/messiah/debug.flag` file on the PS4 to enable `/data/messiah/boot.log` (off by default for zero disk writes).

### DualShock 4 Controls
- **Left Stick / D-Pad**: Move / Navigate menus
- **Right Stick**: Look / Turn
- **L1 / R1**: Strafe Left / Right
- **Cross (X)**: Jump / Possess / Confirm
- **Square**: Action / Interact
- **Circle (O)**: Cancel / Dispossess
- **Triangle**: Crouch
- **R2**: Shoot / Primary Fire
- **L2**: Grenade / Secondary
- **L3**: Walk
- **R3**: Freelook
- **Options**: Pause / Game Menu
- **Touchpad**: Objectives (`F5`)
- **L3 + R3**: Open **Messiah PS4 Quick Menu**
  - **Aspect Ratio**: Toggle live between native **16:9 Widescreen** (`854x480`) and **4:3 Pillarbox**
  - **Cheats**: God Mode, Cheat Keys, Freeze Enemy AI, Teleport Up (Fly), Teleport Forward, Spawn Weapon/Actor, Toggle Wireframe

