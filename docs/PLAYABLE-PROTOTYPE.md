# First controllable prototype (Linux PC)

From the checkout, run:

```sh
./tools/play-prototype.sh
```

The launcher builds the native SDL/OpenGL viewer and opens City1's S1R4 scene
with the local Bob model, textures and skeletal animation. It defaults to
`media/extracted/app`; set `MESSIAH_APP_DIR` to use another extracted installation.
Original game files are required and are not distributed with the code.

The shared PC/PS4 model loader now executes the beginning of City1's actual
compiled `InitScene2` (subroutine2069), with explicit fresh-start query values
104=0/105=0. It captures the first special `InitActor`: Bob1439 and Euler
angles(0,10103,0). The actor ID selects the model definition; Y is converted
from4096 units/revolution to prototype yaw. Other actors or nonzero X/Z
rotations fail explicitly because this renderer supports Bob only.

This is a **script-request bridge**, not completed mission initialization.
The VM deliberately stops before InitActor; it does not claim the constructor,
its angle-variable post-write, preload or later script commands succeeded. The existing prototype creates/render-controls Bob from
the captured request and still uses the selected3DX's start point plus its
prototype60-unit collision offset. No save restoration or intro is active.

- WASD: move relative to camera, with diagonal input normalized.
- Space / Cross: tap for a short jump; hold to jump into flapping and glide.
  Release and press again while falling to flap. Repeated taps build flap
  strength; releasing glide returns to falling.
- Hold the left mouse button and drag: orbit camera; wheel: zoom.
- Home / right stick click (R3): restore the camera behind Bob, default pitch
  and zoom.
- R: return to the scene header spawn; Escape: close.
- Controller: left stick moves, right stick orbits, Cross/A jumps,
  Triangle/Y respawns, Options/Start pauses. P also toggles pause.

Losing PC window focus pauses play and clears queued jumps. Returning focus
keeps it paused until P/Options is pressed. Mouse orbit and zoom stay frozen
while paused. The bounded automatic demo ignores focus changes.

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
still obstruct or crop the actor. The camera now smooths the follow target and contracts gradually after a
large pose. It expands immediately to fit the wings, checks collision after
filtering, and snaps to Bob after respawn. Follow lag is bounded to30 units per
axis. These are prototype camera choices, not recovered original behavior. Bob's feet are aligned using the initial posed mesh bounds.
Falling out of the isolated scene resets the player. This is one static scene;
there is no streaming to the next room.

This is a **PC control prototype**, not a completed Messiah game or PS4 build.
Movement speed180, gravity600, jump260 and body radius30 are explicit prototype
parameters. Animation uses original CMP actions534(idle),553(walk),572(jump)
and580(fall), plus script-requested588(landing), including recovered SpawnAction transitions, serialized group
speeds, loop/hold behavior and blend binding. A prototype selector requests
idle/walk from grounded horizontal travel and jump/fall from vertical velocity.
This is not the original trigger/connection graph. The clock/binding stage runs
once per60Hz simulation tick, never per rendered frame. Collision/body geometry,
root-motion eligibility and scheduling cadence remain prototype choices.
The original landing clip now plays to completion before grounded movement resumes. [Prototype audio](AUDIO.md) now adds ambience, footstep, wing and
landing sounds. No possession, combat, AI, music, saving or complete script
scheduling is enabled. The original scene materials
are shown without complete lighting/transparency processing; lighting, transparency and other rendering differences remain. Initial
objects excluded by the original object flag mask0x8008 are now omitted from
drawing, while their collision geometry remains loaded. This SDL/OpenGL backend is host-only. The separate native Vulkan PS4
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

## Autonomous playable increment — 2026-11-11

The bounded plan for this candidate is complete:

1. Connect temporal camera follow to both PC and native PS4 render loops.
2. Unify keyboard/controller/fall recovery so all collision query positions
   reset together; discard pending jumps on manual reset.
3. Build a runnable candidate and verify movement, framing, animation and audio.

PC: 360-frame demo passes, unchanged final position(-570.757,31,6580.78),
one jump, two landings, no reset, four sound events. Maximum projected extent
is0.7771 with zero clipped frames. Walk/air/final captures are in
`artifacts/play-play-follow-main-final.ppm*`; the airborne capture was inspected.
Core checks:13/13 host and13/13 ASan/UBSan/LSan. Camera tests additionally
exercise lag, pause, respawn snap and changing silhouettes/orbit angles.

Run the interactive candidate with `./tools/play-prototype.sh`.
The native candidate is `build/gpu-ps4/runtime/eboot.bin` (SELF, not an
installable PKG). Previous tested SELF is preserved in
`artifacts/ps4-rollback/0c7c2bbdee577a246712ed97e2459983baec949757a773d9c7fdae676f7b5c09/eboot.bin`.
No new physical-controller or physical-PS4 acceptance is claimed. Possession,
combat and scene progression remain unfinished. This increment improves the
existing exploration prototype; it does not complete original-game behavior.

Native verification: shadPS4 passes360 ticks, audio loopback and framing
(max_extent0.7771, zero clipped frames), under a5GiB cgroup RAM limit with
swap disabled. SELF SHA256: `b83cbff878760794f8e9df9b70587c1fc3d11c954a18c4194b51b91fbc8db75e`.


Latest candidate (camera recenter/focus pause): Home/R3 restores the camera
behind Bob. PC synthetic focus events and virtual controller edge tests pass;
13/13 host and sanitizer tests pass, as do both360-frame/tick PC and shadPS4
movement/audio demos. Native SELF SHA256: `555f7d9f5dd820ac562c5a30790879222522da2e7d38f729490a878a35ca6061`.
See `artifacts/play-recenter-candidate.json`. No physical PS4 acceptance yet.


## Initial scene object draw exclusion — 2026-11-11

The green `invbox` blocks were collision objects drawn by the prototype despite
their initial object flags. The shared3DX query now applies the original
`47ae2e..47ae39` exclusion mask (`object+0xcc &0x8008`) in both GL and Vulkan
scene batch construction. This is a static exclusion gate only: original
runtime eligibility, dynamic visibility, frustum selection and script updates
are not implemented by this change. No color-based removal is used.

City1 retains all110 mesh descriptors for collision;18objects/125triangles are
excluded from drawing. The gate oracle passes65536 low16 flag combinations
with random high16 bits, executing the original test/jne without hooks.
`tools/check_scene_draw_gate.py` records the exact scope. Host13/13 and
ASan/UBSan/LSan13/13 pass. The PC360-frame movement/audio demo is unchanged
(one jump, two landings, no resets, same ending position). Matching airborne
captures contain10289 exact(0,255,128)pixels before and zero after; the new
capture was visually inspected (`artifacts/scene-draw-gate-air.png`).

Native shadPS4 verification also passes360ticks with audio and unchanged
framing/movement. Current SELF SHA256: `4ce0d4fa4a37fc493d10d8c32175e7be5ba67a20c77370157c264301ba8f3bf1`.
Previous recenter candidate is preserved under `artifacts/ps4-rollback/`.
Physical PS4 testing remains outstanding.


### Registered player startup (2026-11-11)

The shared PlayModel now owns a one-actor world registry. Its captured Bob
request initializes an actor instance,34 local variables, a private model
instance, original constructor position snapshots and pending Euler rotation.
The already loaded scene's raw start point is supplied explicitly by both
viewers, before their prototype collision offset. Native scene token1/serial0
are scoped to this isolated prototype; they are not recovered engine globals.

With no prior player and header180 bit2 clear, the original selection stage
publishes Bob as both player and selected actor. Rendering requires that
selection; scale and initial yaw come from the registered actor. World-owned
resources are destroyed before their borrowed model. `play_model_player`
exposes the selected actor for integration/testing.

The registry now receives prototype collision-center position and orientation
after each tick and after resets (including paused resets). Rendering reads
that registered placement and actor-owned local-space pose matrices. The visible
collision body still uses the existing prototype offset and controller. Full InitActor activation, ordered actor
lists, action/pose/movement scheduling and mission continuation remain pending.


### Live placement and pose bridge (2026-11-11)

`play_model_sync` publishes the resolved collision center to actor position0,
keeps the previous changed position in slot3, and updates orientation and the
resolved target. Repeated render synchronization is idempotent. First placement
and a changed reset counter initialize all five position snapshots and clear
old animation blending. Invalid/nonfinite placement fails before writes.

The renderer no longer accepts an independent position/yaw: both graphics
backends draw from the selected actor, using the prototype30-unit center-to-feet
offset. The actor owns its25 local pose matrices and evaluated pose state.
Animation time still advances only in the60Hz prototype tick; drawing alone
never advances it. Paused respawn resets placement and pose without a tick.

These are prototype coordinate/timing conventions. Positions1/2/4 retain their
initial/reset values; local-space bones are not original world-space AI/trigger
inputs. Do not enable the original mission, AI or attachment scheduler against
these fields until its body, pose and action conventions are connected.


### Original initial-action resources (2026-11-11)

Startup now indexes CMP actions, finds the registered actor's initial action
(Bob534), and calls the recovered world animation preparation service. This
loads all three groups into actor-owned resources, runs class/flag/threshold
selection, validates the skeleton, and initializes the playback snapshot.
The selected sequence supplies the visible idle clip. There is no hardcoded
idle animation filename or silent fallback when action preparation fails.

The prototype explicitly supplies RNG words1/2/3 for reproducible startup;
these are not claimed original boot seeds. Current data selects group0,
51rows, serialized speed52428. That speed is retained but not yet used by the
prototype clock. Walk/air clips and their timing still use the prototype path;
actor.current_action remains the prepared initial action even during those
visual states. Action transitions, original timing, events and connections
are not enabled. Keep mission/action queries gated until that lifecycle is
connected. The selected idle also supplies the neutral foot-height anchor.


### Original transitions and animation clock (2026-11-11)

This supersedes the earlier initial-action-only limitation. The actor now
retains the action index/archive/RNG and uses world-owned cached SpawnAction
resources for every requested change. Current action, previous action,
serialized speed, phase, loop flags and blend duration come from original data.
Jump572 uses TESTFLAP (14rows); fall580 uses BFLYLND5 (8rows), replacing the
old possession clip BJMPBPOS. Walk553 is48rows at speed98304 (1.5rows/update).
The neutral foot anchor remains the initially selected idle resource so an
animation transition cannot shift it. Render evaluation reads the binding
without advancing clock/blend, including multiple render calls per tick.

The selector itself is still prototype policy: no original trigger eligibility,
connections, full root motion, action sound dispatch or mission scheduler.
Bobjump's original gravity flag does not override prototype physics. Clock
constraint-release/end-rotation effects are rejected if encountered; the four
selected actions need neither. Failed action requests stop play explicitly.
Reset requests idle, clears phase and blend, and resets position snapshots;
this is a prototype teleport, not original save restoration.


### First live original actor-script branch: landing (2026-11-11)

`play_landing.c` executes compiled Sub_InAirCheckGround2583, including its
actual nested Sub_ChangeStateToNormal2585 and Sub_SetCameraNormal2546. It passes
BobTouchDown588 as the original call parameter. VTrigger's horizontal-contact
bit comes from the prototype's resolved grounded observation; remaining actor
queries read the registered actor. Ceiling-contact flag suppresses landing.
The script clears airborne state bits, sets normal/headtrack, stores its camera
properties and invokes the real SpawnAction bridge. A normal successful landing
executes14operations/5conditions; no instructions or missing services are skipped.

PlayModel invokes this branch while the previous mode is jump/fall. A landing
request selects BRNEND2P (29rows) and uses its original clock/blend. A prototype
movement gate holds horizontal input until the landing clock ends (30ticks
including first-increment suppression). Pause freezes it, reset clears it,
and a new jump can interrupt it. Script camera properties are retained in this
isolated context; the existing prototype follow camera still renders the view.
Ground contact/eligibility, general flight state and the full actor/global
scheduler remain prototype/incomplete. This is not full BobGen or mission start.

The360tick test now walks until tick210 instead of150, retaining enough
actual walking after both landings to test a footstep. Framing/audio checks remain enabled, and both backends now assert the new
303-unit displacement (101 moving ticks at3 units), including land holds; the shorter scenario correctly
failed the4-event audio check and is retained as diagnostic evidence.


## Scripted wing control (2026-11-11)

The playable PC and PS4 loops now load original actions579(BobFlap) and578
(BobGlide), with the existing original transition/clock/pose binding. Actual
compiled subroutine2672 runs the wing phase and its `Move(0,11,0)` contribution.
SetFrame(type28) is implemented and checked against the original executable in
8192 oracle cases. The compiled routine passes195 frame/strength combinations.

The surrounding air controller is explicitly a prototype adaptation of BobGen:
a fresh press while airborne enters flapping; holding for16ticks switches to
glide; released flap ticks add0.3strength until10ticks cause falling. Gravity
increments0.1/0.2 come from CharMain defaults. Entry downward pull is the current
prototype vertical velocity divided by60. Move contributes displacement per
tick, not an accumulating upward acceleration. It passes through the existing
scene sphere sweep and ceiling/floor handling. Initial jumps, horizontal air
motion, state eligibility and touchdown588 remain prototype choices. The full
BobGen scheduler, original jump/root-motion physics, actor injuries, glide's
original idle landing, mutable mission globals and intro remain pending.

Holding the initial jump now enters flight through compiled Sub_Jump at the
animation end. Pause freezes flight ticks; respawn clears flight, strength and
counters. Controller disconnection releases the held button.

Run a bounded flight demo with a fresh screenshot filename:

```sh
./tools/play-prototype.sh 360 artifacts/my-flight.ppm --flight-demo
```

It checks jump -> flap -> glide -> fall -> landing, exact393-unit horizontal
travel, final Y31, one jump/two landings/no resets and six audio events.
The ordinary `--demo` checks303units and five audio events with the shorter
scripted jump. Earlier four/five-event expectations predated jump integration.
Native test marker `/app0/play-flight-demo` selects the same flight sequence;
remove it after testing. It is not a normal-play setting.

PC and shadPS4 flight demos pass with zero clipped frames. Real-scene collision
tests also sweep a5000-unit upward request into the ceiling atY567.99, stopping
vertical velocity, and return a downward request to the floor atY31. This is
host/emulator evidence; physical controller and console tests remain pending.


### Animation-event repair (2026-11-11)

Animation completion now reaches the original actor flag read by scripts,
then clears after script processing and on respawn. The compiled original jump
and fall routines are loaded and tested against this event, including the held
jump transition to flying. Their movement output is not yet used by the live
controller: the controls described above remain unchanged. This is groundwork
for replacing prototype jump physics without losing animation/script timing.


### Live compiled jump movement (2026-11-11)

PC and native now execute Sub_Jump2641 before collision and use its Move output
as vertical displacement. The supplied counter and downward pull survive ticks;
BobJump572 is retained until the script releases it or its animation completes.
Held completion enters flapping with strength-1 as BobGen specifies, then the
existing flap/glide control continues. Releasing after the three-tick minimum
executes original InitFall2637 and selects580. Ground takeoff seeds the
CharMain default pull15 and clears a previous action's end event. Zero resolved
upward velocity feeds back into positive pull after ceiling contact.

This is still a staged port: ground eligibility and same-tick entry are
prototype policy, horizontal air movement and falling gravity are unchanged,
and original animation root motion, wall-angle publication, full
Sub_CheckJumpFallDown and mission-dependent tuning remain pending. The compiled
jump body, including stationary lift, minimum hold and end/state branches, is
now active rather than only tested separately.

The real S1R4 collision integration test starts atY31. Tap, held moving and held
stationary jumps peak atY70,136,193 and land at ticks24,42,33 respectively;
each has one takeoff/landing and no reset. Pause still runs no simulation ticks;
respawn clears the jump counter along with flight state.

`--jump-demo` holds the original jump button continuously from tick90 through139
and exercises jump -> flap -> glide -> fall -> touchdown without a second press:

```sh
./tools/play-prototype.sh 360 artifacts/my-held-jump.ppm --jump-demo
```

Native marker `/app0/play-jump-demo` selects the same bounded test. It checks
393-unit travel and six audio events. `--flight-demo` retains the second-press
scenario, also393units/six events; `--demo` tests tap/release,303units/five events.
Shorter airborne time creates more footsteps; event expectations were updated
from the captured output while preserving exact endpoint/count checks.


### Human test follow-up: handedness and presentation smoothing

The first human run reported jerky movement and mirrored texture lettering.
Raw S1R4 textures EXIT2/ATMBOT4 read correctly; the prototype camera used the
opposite horizontal handedness for the scene coordinates. Shared camera axes
now make screen-right +Z when looking -X, matching increasing U on EXIT signs.
Both renderers and side input use the corrected direction. Asset UVs/pixels
remain unchanged. Six actual EXIT sign edges and physical right strafing at
yaw90/180 are covered by the real-scene test.

PlayRender retains two completed simulation meshes and samples their positions
at accumulator/step between fixed60Hz ticks. Pose/placement snapshots advance
only on ticks; scripts/collision are not run for render samples. The GPU view
and camera bounds use the same interpolated mesh. Reset discards history;
pause retains interpolation fraction. Cost is up to one simulation tick of
presentation latency; it is prototype presentation, not recovered original
animation scheduling. Skinning is now performed per simulation tick rather
than once for every display refresh. Vsynced PC frames no longer add a forced
1ms delay after swap (the delay remains if vsync setup fails).

The user's first session logged141 landings/28 jumps. This alone is not proof
of a collision bug, but the existing controller started a full touchdown after
any brief ground-probe miss. Ordinary walking now retains its animation for up
to three slow falling ticks (velocity -30..0); collision still advances. Real
scripted jumps/flights bypass that grace and sustained falls still land.
Tests cover20 brief misses without landing lock, sustained-fall touchdown,
145 render samples without simulation mutation and immediate reset placement.

Host/sanitizer tests and bounded PC/native held-jump demos pass. Actual visual
smoothness during free play still needs the user's comparison; tight camera
collisions and other movement issues are not ruled out by these checks.
