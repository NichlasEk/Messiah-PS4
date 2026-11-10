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
- Controller: left stick moves, right stick orbits, Cross/A jumps,
  Triangle/Y respawns, Options/Start pauses. P also toggles pause.

SDL controllers can be connected or disconnected during play. Sticks have a
radial18% dead zone and normalized diagonal input. Buttons trigger once per
press. Physical controller testing is pending (user requested continuing
without a connected controller); the virtual SDL test covers connection,
dead zone, diagonal normalization, button edges, disconnection and reconnect.
Build/run it with `cmake --build build/viewer-host --target test_play_input`
and `SDL_JOYSTICK_HIDAPI=0 SDL_JOYSTICK_DEVICE=/dev/null build/viewer-host/test_play_input`
when no physical SDL controller is connected.

The prototype runs movement at 60 fixed ticks/second, independent of rendering.
It applies gravity, a ground probe, sphere collision against the actual scene,
and camera collision. Camera framing uses the current posed body bounds,
centers on the model and increases distance when needed to leave a 15%
viewport margin. Scene collision takes priority over fitting; tight spaces can
still obstruct or crop the actor. The framing follows each rendered pose
directly; smoothing remains future work. Bob's feet are aligned using the initial posed mesh bounds.
Falling out of the isolated scene resets the player. This is one static scene;
there is no streaming to the next room.

This is a **PC control prototype**, not a completed Messiah game or PS4 build.
Movement speed180, gravity600, jump260 and body radius30 are explicit prototype
parameters. Animation now switches between `BOBNIDL1.SKE` (idle), `BWKCYC1P.XXX`
(walk), and `BJMPBPOS.SKE` (air). Walking phase follows resolved horizontal
travel, with a prototype stride of140 world units per cycle; blocked motion
returns to idle. Idle/air advance30 rows per second, with the air pose held at
the last row until landing. Changes blend from the outgoing row over8 fixed
ticks using the existing quaternion/height blending path. Animation advances
only on simulation ticks, not render calls. These mappings, stride and blend
timing are prototype choices, not recovered original action scheduling/root
motion. Rapid transitions can interrupt a blend; there is no separate landing
clip yet. [Prototype audio](AUDIO.md) now adds ambience, footstep, wing and
landing sounds. No possession, combat, AI, music, saving or complete script
scheduling is enabled. The original scene materials
are shown without complete lighting/transparency processing; visible bright
surfaces and other rendering differences remain. This SDL/OpenGL backend is host-only. The separate native Vulkan PS4
executable now shares the model, movement and framing code; its 360-tick
demo passes in shadPS4. See [PS4 graphics](PS4-GRAPHICS.md).

## Bounded check

Use a fresh output name (captures never overwrite an existing file):

```sh
SDL_VIDEODRIVER=x11 xvfb-run -a ./tools/play-prototype.sh \
  360 artifacts/play-check.ppm --demo
```

`--demo` advances one fixed simulation step per rendered frame and supplies a
short input sequence: settle, move forward, jump, then stop. It requires exactly
one jump, two landings, no out-of-scene reset, a grounded ending and at least100
units of horizontal movement. When a capture filename is supplied, the demo also writes `.walk.ppm` and
`.air.ppm` suffix snapshots at frames80 and110. The reference run reports
220 idle ticks,40 walking ticks,100 airborne ticks and6 transitions.
It tests the same movement/collision function as
interactive input, but does not prove physical keyboard operation.

360-frame reference: ticks360, jumps1, landings2, resets0, grounded1,
position(-570.757,31,6580.78). The final GL texture readback also passes.
Explicit `SDL_VIDEODRIVER=x11` is necessary with Xvfb on a Wayland desktop;
otherwise SDL can select the live Wayland display despite the Xvfb wrapper.

The user also confirmed movement and jumping with the physical keyboard in the
live PC window. The same 360-frame demo passes AddressSanitizer and
UndefinedBehaviorSanitizer (graphics-driver leak detection disabled).


The camera regression also reports `play_framing max_extent=0.507708
clipped_frames=0` over all 360 reference frames. Extent 1 is the viewport edge;
the demo fails if any posed bounds exceed it. `tests/test_play_camera.c` checks
portrait/wide viewports and orbit angles. `tests/test_play_pad.c` feeds synthetic
ScePad-format samples through the same decoder used by the native executable,
covering radial dead zone, normalized diagonal motion, one-shot buttons,
failed/disconnected reads and reconnection. Native byte axes now have the same
radial response curve as SDL signed axes. These are software input checks;
physical hardware and the emulator's full controller delivery path remain unverified.


Footstep and wing variants now use the recovered sound selector and cached CMP
IDs, with an explicit independent prototype RNG snapshot. Event timing remains
prototype behavior; see [audio integration and limits](AUDIO.md).
