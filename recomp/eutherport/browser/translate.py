#!/usr/bin/env python3
"""WASI Python entry point run inside browser python.wasm to lift MessiahD3D.exe -> /work/out/*.c."""
import os
import sys
from pathlib import Path

def main():
    work = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("/work")
    os.environ["RECOMP_PURE_DECODER"] = "1"
    sys.path.insert(0, str(work))
    import lift_x86
    exe_path = work / "slus_207_12.elf"  # passed via GradiusTranslator.translateElf(exeBytes, ...)
    out_dir = work / "out"
    out_dir.mkdir(parents=True, exist_ok=True)
    lift_x86.discover_and_lift(exe_path, out_dir, num_chunks=16)

if __name__ == "__main__":
    main()
