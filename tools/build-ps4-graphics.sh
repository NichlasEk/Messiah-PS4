#!/usr/bin/env bash
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_dir"
export OO_PS4_TOOLCHAIN="${OO_PS4_TOOLCHAIN:-/opt/openorbis/OpenOrbis/PS4Toolchain}"
stack_dir="${PS4_STACK:-$project_dir/../ScummVM-PS4/.tools/opengnm-stack}"
fself_tool="${CREATE_FSELF:-/home/nichlas/ut99-orbis/build/create-fself-current}"
[[ -x "$fself_tool" ]] || { echo 'Set CREATE_FSELF to an OpenOrbis create-fself executable' >&2; exit 1; }
cmake -S . -B build/gpu-ps4 -DCMAKE_TOOLCHAIN_FILE=cmake/openorbis.cmake -DMESSIAH_BUILD_GPU_SCENE=ON -DPS4_STACK="$stack_dir"
cmake --build build/gpu-ps4 --target messiah_gpu_scene -j 2
mkdir -p build/gpu-ps4/runtime
"$fself_tool" -in=build/gpu-ps4/native/ps4/messiah_gpu_scene.elf -out=build/gpu-ps4/runtime/messiah_gpu_scene.oelf --eboot build/gpu-ps4/runtime/eboot.bin --paid 0x3800000000000011
sha256sum build/gpu-ps4/runtime/eboot.bin
