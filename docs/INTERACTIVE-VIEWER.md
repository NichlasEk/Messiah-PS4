# Interactive PC research viewer

Verified 2026-11-09 on Linux. This renders decoded 3DX initial poses; it does
not run game scripts, actors, animation, collision, or PS4 code.

## Run

Requires Python 3.10+, NumPy, Pillow, PyOpenGL, SDL2 2.0.18+ (SDL2-compat also
tested), and OpenGL 2.1 compatibility support. Run from the repository root:

```sh
python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx
```

Drag the left mouse button to orbit; scroll to zoom; WASD pans relative to the
camera; Q/E moves vertically; Home resets; Escape exits.
`--animation-fps 16` enables diagnostic STM playback. Space pauses/resumes;
left/right arrows step a frame and pause. See [playback research](TEXTURE-PLAYBACK.md). The window resizes.
`--up z` switches diagnostic up-axis (default Y); neither establishes original
camera conventions. Textures repeat with nearest sampling, without lighting,
alpha blending, or backface culling. External STM sequences use a static frame (default zero; choose with
`--texture-frame N`). Unresolved materials use placeholders. See [STM](STM.md).

## Reproducible host check

```sh
python3 -m unittest discover -s tests -v
xvfb-run -a -s '-screen 0 1280x900x24' env SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx --frames 30 --smoke-input --screenshot artifacts/interactive-input-verified.png --report artifacts/interactive-input-verified.json
```

Output files must not already exist. The bounded test injects mouse motion and
wheel events through SDL, then checks event counts and actual zoom distance.
Camera tests cover view matrices, clamp limits, pan/reset, and axis conversion;
wheel tests cover fractional scrolling, reversed direction and integer fallback.
SDL2-compat can preserve precise wheel Y while zeroing integer Y; the viewer
uses the precise field when nonzero. Keyboard pan/reset is unit-tested through
the camera API, not injected through SDL. Physical mouse/keyboard remains untested.

Observed: 24 unit tests passed; Acs02 rendered 30 frames with 121 objects and
2,994 triangles, placeholders 17 and 62, no reported OpenGL error. Injected
input produced yaw 41, pitch 17, and distance/radius 2.2025580109863494.
Renderer: llvmpipe (LLVM 23.1.4). This is not a GPU performance or PS4 result.
The screenshot was inspected for visible textured geometry, not original parity.

## Original reference startup

The supplied installation was copied into `artifacts/original-probe/game`.
Wine used its own `artifacts/original-probe/prefix`, a private Xvfb display,
and `MessiahD3D.exe -i -x +!` from that copy. Resolution and graphics setup
were advanced through their dialogs. `screen-after-launch.png` shows the
original main menu; `status-after-launch.json` records the process still alive
at capture. No gameplay or matching scene reference has been captured yet.
The dedicated Wine server and Xvfb were stopped after capture. Game copies,
prefixes, logs, screenshots and exported assets remain ignored and local.
