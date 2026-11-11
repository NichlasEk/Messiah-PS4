# Messiah-PS4

Research toward a native PS4 port of **Shiny Entertainment's Messiah (2000)**.
A first controllable Linux PC prototype is available: move Bob around City1
with WASD, jump with Space, and orbit the camera with mouse drag. Run
`./tools/play-prototype.sh`; see [controls and limitations](docs/PLAYABLE-PROTOTYPE.md).

A native OpenOrbis executable now renders textured City1 and animated Bob,
with shared movement and collision verified in shadPS4. Original compiled
jump, flap and landing routines now drive parts of Bob's movement. Rendering
interpolates fixed-tick poses, and scene lettering/side controls use corrected
handedness; the latest PC movement improvements have been user-tested.
See [PS4 graphics and controls](docs/PS4-GRAPHICS.md).
[Native audio](docs/AUDIO.md) now supplies City1 ambience and prototype Bob
footstep/jump/landing events on SDL and SceAudioOut, verified by recorded output
on PC and shadPS4. VM sound callbacks now feed an owned playback bank with per-actor cleanup and
original volume/stop/query controls. Original full scheduling, spatialization
and music remain incomplete. No installer PKG or
physical-console result exists yet, and this is not the complete game.
No original engine source has been identified in this investigation. This project is unrelated to NetEase's Messiah engine.

## Local installation inventory

Requires Python 3.10+ on Linux and your own legally obtained installation.
Keep original files in `media/` or outside this repository.

```sh
mkdir -p artifacts
python3 tools/inventory.py '/path/to/Messiah' > artifacts/inventory.json
python3 -m unittest discover -s tests -v
```

The tool reads files, streams SHA-256 hashes, counts extensions, checks common
signatures and PE machine fields, and flags script candidates by extension.
It does not extract archives, execute game code, or decode Messiah formats.
Symlinks are skipped. Errors produce a nonzero exit status; inspect the report.
Run against a stationary installation, not a concurrently modified directory.
Reports contain relative filenames and hashes; keep them local by default.

See [technical investigation](docs/INVESTIGATION.md) and [handoff](HANDOFF.md).
Original game assets, executables, scripts and generated reports are not included.

First format milestone: [IDX/DTA and SCN observations](docs/FORMATS.md).
Run `python3 tools/probe.py media/extracted/app > artifacts/formats.json`.

[3DX geometry reader and PC preview](docs/3DX.md) now cover the supplied
319-file corpus structurally. Initial scene transforms and embedded textures are now supported by the
[set exporter](docs/TEXTURED-SETS.md); gameplay remains unimplemented. Derived meshes and previews stay local.

[Interactive PC viewer](docs/INTERACTIVE-VIEWER.md) supports orbit, zoom and pan:

```sh
python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx
```

Requires NumPy, Pillow, PyOpenGL, SDL2 (2.0.18+), and desktop OpenGL 2.1.

[STM external sequences](docs/STM.md) now supply static texture frames; all
67 files (26,485 frames) pass bounded decoding. Playback timing remains unknown.

[Texture playback](docs/TEXTURE-PLAYBACK.md) is available with an explicit
`--animation-fps` test rate, pause and frame stepping. Original timing and
transparency remain under investigation.

The [full-port mission](docs/MISSION.md) is active. A [native C asset library](docs/NATIVE.md)
now builds for Linux and OpenOrbis; the separate graphics target produces a PS4 SELF.

A standalone **native C host viewer** now renders 3DX sets and STM textures
without Python. See [build/run instructions and verification](docs/NATIVE.md).
All 319 3DX files match the reference decoder; the Acs02 static render is pixel
identical. The separate control prototype and PS4 renderer are described above;
original gameplay integration remains incomplete.

The native startup resource probe follows the SCN's original initial-load and
spawn flags, resolves model names case-insensitively, and retains the selected
models together while decoding their geometry and collision trees:

```sh
cmake -S . -B build/native-host -DMESSIAH_BUILD_SCRIPT_PROBE=ON
cmake --build build/native-host
build/native-host/messiah_world_probe media/extracted/app/pc/city1.scn media/extracted/app/pc/3dxprj
```

All eight supplied SCN files pass; their 319 model references resolve and eight
startup models decode. Missing or ambiguous names and malformed startup models
fail the probe. This is resource preflight only: it preserves pre-load scene
flags and does not yet perform scene postprocessing or activation.

To prepare a native Bob actor at each flagged startup position, add explicit
CMP/actor/model/cache inputs:

```sh
build/native-host/messiah_world_probe \
  media/extracted/app/pc/city1.scn media/extracted/app/pc/3dxprj \
  media/extracted/app/Messiah.cmp 1439 \
  media/extracted/app/pc/actors/bob/Mod/Test/bob.dcr \
  media/extracted/app/pc/actors/bob/Mod/Test/BOB.000max
```

This owns the actor's locals, AI constructor state, adjusted position and private
model instance in `MessiahWorldActors`; the model resource stays shared and is
released after the registry. All eight SCN startup positions pass this path
under ASan/UBSan. Bob and quality index0 are explicit diagnostic inputs, not
selection by the original startup scripts. Handles are native ownership tokens,
not original traversal order. Removing/replacing actors invalidates old handles.
Action validation, animation scheduling, collision association, scene activation
and gameplay remain to be connected.


The optional trailing `anim.idx anim.dta seed0 seed1 seed2` arguments also
prepare each actor's actual current action. For the command above, append:

```sh
media/extracted/app/pc/anim.idx media/extracted/app/pc/anim.dta 1 2 3
```

This is an explicit PRNG snapshot, not the original boot seed. The registry owns
copied action metadata and animation group/part arrays; archive bytes remain
shared until registry destruction. With seeds1,2,3, Bob's initial action534
selects group0, one part,51 rows,25 nodes, height ratio0.822774 and packed
speed52428. All eight level preparations pass. This differs from the model
viewer's manually selected idle clip. Action transitions and gameplay remain pending.

The animation-enabled world probe now calls120 persistent actor pose updates
from an explicit phase-zero snapshot through the clock, actor-to-model binding,
skeletal pose and skinned mesh. The registry retains playback, orientation and
owned skeletal matrices between calls.
It uses the selected group's packed speed and animation flags at the actual
spawn position, with an explicit identity orientation. City1 produces95 changed
poses and18626 triangles per step. All eight level starts pass (960 evaluations)
under ASan/UBSan. End-action rotations now compose with the current orientation; linked-actor
constraint releases still fail explicitly until their world service is connected.
Each update commits all pose-stage changes together; budget/evaluation errors
retain the previous state and matrices. These stages do not move the actor,
run scripts, advance actor counters or establish scheduler cadence.
The clock and model-binding stages each match8192 original-code cases.

The persistent pose stage also computes a requested position using original
post-pose root-motion rules: animation delta filtering, signed action offsets,
additional velocity and orientation. This target is retained separately from
actual actor position. An explicit ordinary sphere-collision stage can now resolve
that target over the active scene registry and commit position/response flags.
It uses the actor's stored previous orientation and requires a runtime offset and
branch eligibility from the caller. The explicit end-of-motion stage advances
position/orientation history and clears temporary velocity. The separate type-bit20
physical-motion branch now applies original gravity/terminal-threshold behavior
and persistent world velocity, matching8192 complete original function calls.
Ground-response physics for other actor types and scheduler integration remain.
The movement suppression bit uses separate runtime actor+186 flags, not the
header-derived actor+180 flags.
The arithmetic matches8192 original-code cases. Action-relative transforms now follow the original selector: action+6 zero uses
orientation directly; nonzero composes the stored action rotation with it. Pose
and motion target use the same resulting matrix. Linked constraint releases
still report missing service. Initial action-rotation state remains an explicit
snapshot until full startup/script transitions are integrated.

Ground-contact response is now available as a separate verified stage, covering
falling/grounded velocity, fallback-ray height, ground flags and model plane.
It matches8192 original-code cases with explicit collision results; the fallback
query alone is stubbed in that comparison. The world actor ground stage now runs
the real sphere query and optional1000-unit point ray, damps physical X/Z velocity
and commits the resulting target and ground snapshot atomically. Moving-platform
response and actionbit10 shared-snapshot handling remain outstanding.
Append `--ground-probe` to the full animation-enabled world-probe command for
a one-step diagnostic against the selected spawn scene. This uses an explicitly
enabled diagnostic registry; it does not perform original game scene activation.

`--motion-probe` instead runs120 explicit pose/ground/collision/history steps in
that diagnostic scene. The local Bob corpus regression is:

```sh
python tools/check_world_motion.py build/native-host/messiah_world_probe media/extracted/app
```

All eight supplied level starts land and retain stable height, grounded flags
and zero vertical velocity for at least91 final steps (960steps total).
Animation root motion still moves X/Z; this is not complete immobility or proof
of the original scheduler, scripts, dynamic platforms or PS4 gameplay.

The diagnostic movement sequence also publishes actor contact data before
advancing history. Queries18/44/26 now read computed contact angles and the
primary ground material snapshot. Angle/normal/history publication matches8192
complete original-code cases. The diagnostic now runs three synthetic contact
query assignments through the script VM for each level; original actor scripts
are not yet part of this movement sequence.

`messiah_world_actor_run_script` binds the VM to owned actor variables, the live
actor model and contact queries. Actor flags, direction and state update that
actor; external engine services and nested subroutine lookup retain their own
context. Missing contact data fails without falling back to an external snapshot.
Script failures can follow earlier writes; this API does not roll back a script
or supply scheduling, action transitions or AI services.

`messiah_world_probe ... --script-probe [counter [ai-seed]]` runs the original actor program after
the same diagnostic motion sequence. It loads constructor globals and owned
subroutines, binds vector operations to the actual actor position and variables,
and provides camera properties and literal script output. Missing engine services
fail the command. Bob1439 in city1 currently completes19operations/24conditions
and stops on query28 (shared game counter), rather than inventing a clock value.
This probe does not establish the original script/movement scheduler order.

World query28 now reads an owned shared game state. Its counter starts unknown;
`messiah_world_counter_set` restores an explicit value and
`messiah_world_counter_advance` advances it once with32-bit wrap. Running actor
scripts does not advance it. The optional diagnostic counter argument initializes
this state once for the world; omitted means unknown and query28 still fails.
With counter0, Bob now executes SpawnAction586 and AI call208, reaching call201. No complete scheduler or automatic tick rate is implied.

World SpawnAction now owns a bounded cache of action animation resources, keeps
prior groups alive across blends and repeated transitions, and updates action
history, body properties, rotation and pose flags together. First root displacement
is suppressed after the transition as in the original pose state. Query61 reads
the owned previous-action field. Negative action types, constraints and sound
dispatch remain unsupported. The city1 diagnostic transitions534->586, evaluates
all25pose nodes with blend3->2. The AI update uses an explicit single-actor
diagnostic list; target search call201 remains unavailable.
The extra pose evaluation is a diagnostic stage, not a complete game tick.

`messiah_world_actor_update_ai` accepts an ordered list of live actor handles and
explicit attachment/group indices, plus target indices. It reads current AI,
health, flags and positions and commits the updated AI and target counter reset
together. Invalid/stale/duplicate references, traversal exhaustion or arithmetic
failures leave actor states unchanged. The host still supplies actual list order
and membership; this API does not acquire targets or advance a scheduler.

Call201 now decodes and dispatches target-check requests to an explicit service.
The decoder matches8192original-code cases. Bob requests key5450, interval10,
force0 (deferred search). The probe still returns an error because world target
scheduling/search is not connected; dispatch alone does not execute a search.

AI scheduling now combines timer/RNG updates with queued or immediate dispatch.
The complete scheduling path matches4096original-code cases, including duplicate
queued actors. Capacity and service failures preserve scheduler state. Immediate
search still requires an implementation callback, and queued work requires later
execution. Persistent world queue ownership and search integration remain pending.

The world now owns a persistent AI queue and explicitly initialized CRT RNG;
actors own growable timer tables whose deadlines survive script calls. World
target checks use the actor's active_time counter. Queue processing removes the
oldest job only after successful search, or drops it when its actor has vanished
or is absent from the host-supplied live AI list. Search callbacks remain required;
the original-script probe is not yet connected to actual world perception.

World perception now snapshots live actor positions, poses, header sight metadata
and action noise, evaluates sight angles and static-scene rays, then publishes
owned handle contacts and AI flags/counters/seen bytes together. Failed searches
preserve actors and shared collision carry. Contact discovery does not assign a
current target. Explicit AI/object traversal order is still supplied by the host.

With `--script-probe 0 1`, the diagnostic explicitly initializes the world clock
and separate AI CRT seed. Bob now passes call201; its queued search executes and
the queue becomes empty. This single-actor search finds no contacts. The original
script reaches28operations/33conditions and stops at call83. A separate two-actor
test verifies a visible contact and rollback on invalid scene data. Full scene
population, dynamic collision handling and normal scheduler order remain pending.

The core of call83 is now implemented and matches8192original-code cases. It
returns the first eligible nearby actor, can include the caller, and retains
previous shared results on a miss. World integration still needs the original
actor+0x54 offset and shared result storage; the script probe still stops at83.

Call83 now dispatches through the world and stores shared results and selected
actor handles. Eligible candidates require an explicit actor+0x54 offset snapshot;
its complete lifecycle remains unresolved. The probe does not supply a guessed
zero. Bob's current flags exclude him from that search, so83 legitimately completes
and the script reaches32operations/34conditions before call157 in subroutine2134.
