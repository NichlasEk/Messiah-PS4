# First controllable prototype (Linux PC)

From the checkout, run:

```sh
./tools/play-prototype.sh
```

The launcher builds the native SDL/OpenGL viewer and opens City1's S1R4 scene
with the local Bob model, textures and skeletal animation. It defaults to
`media/extracted/app`; set `MESSIAH_APP_DIR` to use another extracted installation.
Original game files are required and are not distributed with the code.

- WASD: move relative to camera, with diagonal input normalized.
- Space: jump on a new press while grounded.
- Hold the left mouse button and drag: orbit camera; wheel: zoom.
- R: return to the scene header spawn; Escape: close.

The prototype runs movement at 60 fixed ticks/second, independent of rendering.
It applies gravity, a ground probe, sphere collision against the actual scene,
and camera collision. Bob's feet are aligned using the initial posed mesh bounds.
Falling out of the isolated scene resets the player. This is one static scene;
there is no streaming to the next room.

This is a **PC control prototype**, not a completed Messiah game or PS4 build.
Movement speed180, gravity600, jump260 and body radius30 are explicit prototype
parameters. Original animation state transitions/root motion are not wired:
Bob loops `BBRNIDLE.SKE` even while moving. No possession, combat, AI, audio,
saving or complete script scheduling is enabled. The original scene materials
are shown without complete lighting/transparency processing; visible bright
surfaces and other rendering differences remain. The PS4 target still builds
only the runtime static library; this SDL/OpenGL backend is host-only.

## Bounded check

Use a fresh output name (captures never overwrite an existing file):

```sh
SDL_VIDEODRIVER=x11 xvfb-run -a ./tools/play-prototype.sh \
  360 artifacts/play-check.ppm --demo
```

`--demo` advances one fixed simulation step per rendered frame and supplies a
short input sequence: settle, move forward, jump, then stop. It requires exactly
one jump, two landings, no out-of-scene reset, a grounded ending and at least100
units of horizontal movement. It tests the same movement/collision function as
interactive input, but does not prove physical keyboard operation.

360-frame reference: ticks360, jumps1, landings2, resets0, grounded1,
position(-570.757,31,6580.78). The final GL texture readback also passes.
Explicit `SDL_VIDEODRIVER=x11` is necessary with Xvfb on a Wayland desktop;
otherwise SDL can select the live Wayland display despite the Xvfb wrapper.

The user also confirmed movement and jumping with the physical keyboard in the
live PC window. The same 360-frame demo passes AddressSanitizer and
UndefinedBehaviorSanitizer (graphics-driver leak detection disabled).
