# Texture playback and original-runtime investigation — 2026-11-09

The host viewer can now update STM textures over time without rebuilding scene
geometry. Playback is opt-in at an explicit diagnostic rate, not claimed as
original speed. Existing static-frame behavior remains the default.

```sh
python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx --animation-fps 16
```

Space pauses/resumes, right/left arrows step one frame and pause. Different
sequence lengths wrap independently. `--texture-frame N` selects the starting
position. Elapsed monotonic time determines the frame; render rate does not.
Only changed frames are decoded and uploaded with `glTexSubImage2D`; encoded
sequences stay in memory, not all expanded frames. The exporter remains static.
The original's scheduling, phase, wrap semantics and fixed-point rounding are
not reproduced by this diagnostic clock.

## Local executable evidence

Addresses refer to the same supplied MessiahD3D.exe identified in `3DX.md`.
Evidence is static inspection of `artifacts/messiah-disassembly.txt` and PE data,
not a dynamic trace. No executable or original assembly is committed.

The material dispatch table at 0x814040, selected by the descriptor's byte +54
in 0x4c85d0, maps external types as follows:

| Type | Initialization branch | Callback |
| --- | --- | --- |
| 1 | 0x4c8680 | 0x4c1bd0 |
| 17 | 0x4c87a5 | 0x4c1c10 |
| 21 | 0x4c885b | 0x4c1c50, state +24 = 0 |
| 25 | 0x4c8912 | 0x4c1c50, state +24 = 1 |

Callbacks for types 1 and 17 call 0x4c0e70 with a final boolean of 0 and 1
respectively. Types 21/25 additionally call 0x4c0a70. This is evidence for
separate effects, not enough to assign an alpha-blending rule. In particular,
the type-17 branch also samples RGB555 pixels and computes channel averages
around 0x4c13c8–0x4c1495; treating its type as a simple transparency flag would
be premature.

The shared routine confirms the STM header/table layout: frame address uses
base + header[12] + offsets[index] (0x4c1036–0x4c103e). Literal and repeated
runs follow signed counts (0x4c1069 and 0x4c1170); rows use the stored width.
This independently supports the earlier corpus-derived decoder.

At 0x4c1aba–0x4c1b43, the animation state at +12 accumulates a value involving
the float at 0x813d08 (32768.0) times the global float at 0x4fd94c. The selected
frame comes from the upper 16 bits; start/end bounds are shifted left 16 bits.
Initialization at 0x4c1b6f sets start zero and end to the STM frame count.
The updates are also gated by per-material state. This supports a 16.16-style
clock with a half-frame multiplier per global-time unit, but the global-time
unit and scheduling have not been established. It does NOT establish 16 FPS
(or any other wall-clock rate). The value 16 in the example is a chosen test rate.

Next research: find the writer and units of global 0x4fd94c, capture gameplay
with one matching animated material, and trace final renderer blend/alpha state.
Transparency, effect callbacks and original timing remain unimplemented.

## Verification

32 tests pass, including clock independence from render frequency, pause,
resume, stepping, wrap and invalid input. SDL key dispatch has not been manually
verified; clock behavior is unit-tested. A bounded 450-frame test on llvmpipe
advanced 450 diagnostic steps through both Acs02 sequences, wrapping them to
frames 81 (369-frame sequence) and 22 (428-frame sequence). Each received 450
uploads. Final GL texture bytes were read back and matched decoded RGB bytes.
This verifies actual texture updates, not just a counter. No OpenGL error was
reported. Local report: `artifacts/animation-test.json`.

```sh
xvfb-run -a -s '-screen 0 1280x900x24' env SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx --animation-fps 16 --test-step 0.0625 --frames 450 --verify-textures --report artifacts/animation-test-new.json
```

`--test-step` deliberately replaces elapsed time and requires a bounded run.
Reports refuse to overwrite existing files. These are Linux host results,
not PS4 validation or proof of original visual fidelity.

A separate real-time desktop run on NVIDIA GeForce RTX 4090 rendered 180 frames
in approximately 3 seconds. Both textures advanced to frame 47 with 47 uploads;
final texture readback matched on this driver too. The bounded window closed
automatically. Local report: `artifacts/animation-desktop.json`. This is a host
GPU check, not a PS4 result or a general performance benchmark.
