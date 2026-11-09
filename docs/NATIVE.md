# Native asset library

The C99 STM reader is the first shared runtime component. It uses no Python,
heap allocation, graphics API or game-specific host service. Input is borrowed
and immutable; the caller supplies a palette-index output buffer. Views must
be produced by `messiah_stm_open`, kept unmodified, and not outlive their data.
On failure, decoding may have partially written the output; discard it.

The reader checks header/table layout, nonempty dimensions, a 16,777,216 pixel
limit, strictly ordered offsets and bounded literal/repeated runs. All scalar
fields are decoded explicitly as little-endian; no packed struct casts or
unaligned host loads are used. Palette bytes remain in the borrowed input.

## Build and test on Linux

```sh
cmake -S . -B build/native-host -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build/native-host
ctest --test-dir build/native-host --output-on-failure
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/stm.c -o build/native-host/libstm-compare.so
python3 tools/check_native_stm.py build/native-host/libstm-compare.so media/extracted/app/pc/3dxprj > artifacts/native-stm-comparison-new.json
```

The small shared library is only a host differential-test bridge. The standalone
C test uses AddressSanitizer and UndefinedBehaviorSanitizer in the above build;
it covers valid runs, every truncation of a synthetic input, output capacity,
frame bounds, overflowing output and oversized header counts. The Python corpus
comparison runs the unsanitized bridge and compares every decoded pixel byte.
The synthetic test keeps assertions active even for Release builds.

## OpenOrbis cross compilation

```sh
cmake -S . -B build/native-ps4 -DCMAKE_TOOLCHAIN_FILE=cmake/openorbis.cmake
cmake --build build/native-ps4
```

`OO_PS4_TOOLCHAIN` can override the default SDK path. This produces
`build/native-ps4/libmessiah_assets.a`, targeting x86_64-pc-freebsd12-elf and
btver2. It is an asset library, not an executable, package or tested console
program. No PS4 loader, graphics backend or game runtime is linked yet.

Verified locally: 67 STM files, 26,485 frames, every native output byte equal
to the Python reference. Report: `artifacts/native-stm-comparison.json`.
The sanitized host test and OpenOrbis archive build both passed.

## 3DX native reader and host renderer

`messiah_3dx_open` now validates the complete supplied 3DX layout: initial
transforms, vertices, triangle/quad indices, UVs, aggregate counts, material
references, trailing metadata blocks, embedded palettes/pixels and external
name blocks. Shared geometry is explicitly rejected (none occurs in this
corpus). 4/16-bit texture payloads can be bounded by the reader; the host renderer
currently requires 8-bit embedded pixels or supported external STM files.
Descriptor arrays belong to the caller and must remain alive and unchanged,
along with the input. On failure the view is invalid and arrays may be partial.
C accessors return local/world vertices and polygon data without unaligned loads.

All 319 original files match the Python reference exactly: 13,559 meshes,
341,564 local and world vertices, 259,468 source polygons with their UVs and
material IDs, and 8,330 texture descriptors/payloads. Every palette and external
name block also matches. Local report: `artifacts/native-3dx-comparison.json`.
All 319 originals additionally passed native parsing/accessor traversal under
AddressSanitizer and UndefinedBehaviorSanitizer. Synthetic checks cover every
truncation, non-finite coordinates, invalid indices/palettes, descriptor capacity,
and 10,744 individual bit mutations of a complete fixture.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/stm.c native/src/mesh3dx.c -o build/native-host/libassets-compare.so
python3 tools/check_native_3dx.py build/native-host/libassets-compare.so media/extracted/app/pc/3dxprj > artifacts/native-3dx-comparison-new.json
build/native-host/test_native_3dx media/extracted/app/pc/3dxprj/*.3dx
```

The Python viewer can optionally exercise this bridge with
`--native-library build/native-host/libassets-compare.so`; its default remains
the independent Python reference. This bridge is only a migration/testing aid.

The standalone native host viewer needs **no Python at runtime**:

```sh
cmake -S . -B build/viewer-host -DMESSIAH_BUILD_HOST_VIEWER=ON
cmake --build build/viewer-host
build/viewer-host/messiah_viewer media/extracted/app/pc/3dxprj/Acs02.3dx 0 16
```

Arguments after the model are optional: frame limit (0 = interactive), explicit
diagnostic STM FPS (0 = static), and a new PPM screenshot path (bounded run only).
It uses system SDL2 2.0.18+ and OpenGL 2.1. Left-drag orbits, wheel zooms, WASD/QE
pans, Space pauses, arrows step and pause, Home resets the camera, Escape exits.
Native input controls are implemented but have not yet been manually accepted.
Missing/invalid external textures cause a diagnostic failure instead of a
silent placeholder. Local case-insensitive lookup rejects external symlinks.
This host-specific backend is deliberately excluded from OpenOrbis builds.
The native asset library, including 3DX, cross-builds successfully for OpenOrbis.

Acs02 native rendering: 121 objects, 2,690 vertices, 2,994 triangulated faces,
63 textures including two playing STM sequences. All GL textures were read back
and matched CPU-decoded bytes. A controlled static llvmpipe capture is **pixel
identical** to the independent Python viewer (1100x800; zero differing pixels).
Local evidence: `artifacts/native-render-comparison.json`,
`artifacts/native-c-static.ppm`, `artifacts/python-static.png`.
An animated 120-frame llvmpipe run passed too (`artifacts/native-c-viewer.png`).
A real-time 180-frame RTX 4090 run advanced each sequence 47 times and passed
texture readback (`artifacts/native-c-desktop.log`); its bounded window closed.

These checks establish native/Python consistency for the tested initial pose,
not parity with the original game. Original timing, transparency, lighting,
world placement/visibility, characters and gameplay remain outstanding. The
native executable runs on Linux; it is not a PS4 executable or package.

## Collision movement probe in the native viewer

The host viewer now exposes the verified initial-scene movement loop through a
visible radius-2 sphere. Press **C** to enter/leave the collision probe,
**WASD/QE** to move the sphere, **R** to reset its position, and drag/wheel to
orbit/zoom the camera. It is a free-moving diagnostic sphere without gravity,
actor animation or a game spawn point. Initialization searches at most 1,024
sample polygons for a reproducible contact; failure leaves normal viewing
available. Caller workspaces are allocated once, with a one-million-node cap.

```sh
build/viewer-host/messiah_viewer media/extracted/app/pc/3dxprj/Acs02.3dx
```

A finite reproducible demonstration performs one motion through a selected
polygon, shows the adjusted sphere position and saves a screenshot:

```sh
xvfb-run -a env SDL_VIDEODRIVER=x11 LIBGL_ALWAYS_SOFTWARE=1 \
  build/viewer-host/messiah_viewer media/extracted/app/pc/3dxprj/Acs02.3dx \
  3 0 artifacts/collision-probe-new.ppm --collision-demo
```

Capture paths must be new (exclusive creation). Overlay colors: yellow sphere,
blue initial point, red requested movement/endpoint, green actual movement.
The overlay deliberately draws through geometry for inspection. This is a
host diagnostic overlay, not intended game graphics or a PS4 backend.

Verified locally: demo made one contact in two queries, changed its target
position and passed all texture readbacks on llvmpipe. Capture
`artifacts/collision-probe-1.png` was visually inspected. An isolated Xvfb/XTest
keyboard run toggled C, moved with W, reset with R, exited probe mode and closed
normally: 109 interactive motions, 316 frames, texture readback PASS. Those
manual-direction motions made no contacts; the deterministic demo covers the
contact itself. No unattended desktop session remains running. Normal-view
capture remains byte-identical to `artifacts/native-c-static.ppm` after the
change. Local logs/screenshots are ignored and not shipped with source.

## Animation archive and packed payload decoder

`messiah_animation.h` provides allocation-free borrowed views of `pc/anim.idx`
plus `anim.dta`, exact-name lookup, and individual decoded track/sample access.
The index consists of 128-byte records: a terminated name within the first 120
bytes, then little-endian offset and length. Padding is not required to be zero.
The payload header is 12 bytes: opaque u16 field0, u16 track count, opaque u32
field4, u16 sample count, and unused bytes. Each 12-byte track holds a u16 ID,
three signed16 values scaled by the binary32 value 0.1, and an absolute payload
byte offset to sample data. Each sample contains four signed16 values scaled by
2^-14. These names describe storage, not established skeletal/time semantics.

Views must come from the open functions, remain unchanged, and keep their input
bytes alive. Opens validate all index extents or track/sample extents before
publishing a view. Accessors check requested indices. Failures leave outputs
unchanged. No platform paths, heap allocations, or original asset bytes are
embedded in the library. Exact case-sensitive archive lookup follows 469740;
external-file fallback and the original resource cache are not yet implemented.

`tools/check_animation.py` runs original 469832..469997 under Unicorn, replacing
only its allocator. All 1,076 local archive entries passed: 67,803 tracks and
1,664,595 four-float samples matched bitwise, including the retained header
fields. The original padding bytes are not compared. Local report:
`artifacts/animation-oracle.json`. Reproduce with:

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/animation.c -o build/native-host/libanimation.so
.tools/vm-oracle/bin/python tools/check_animation.py media/extracted/app/MessiahD3D.exe media/extracted/app/pc build/native-host/libanimation.so
```

The seven sanitizer tests cover malformed/truncated animation input as well as
previous native components. PS4 static-library compilation also passes. This
establishes resource decoding, not interpolation, skinning, actor transitions,
rendered animation, or console execution.

### Concatenated action animation resources

`MessiahAnimationSequence` represents consecutive resources without copying
original bytes. Its borrowed parts must be validated animation views and stay
alive and unchanged. `sequence_open` validates all parts before publishing the
view; accessors expose the combined rows/samples. This matches original 440700:
field0 sums modulo 65536, field4 and sample count come from the first part, rows
append in order, and each later row ID gains the sum of earlier field0 values
modulo 65536. Vector/sample data remains unchanged.

The native API rejects mismatched sample counts and total row counts above
65535. The original does not guard these cases and may read beyond an input or
truncate its result count. No such unsafe original behavior is reproduced.
This is resource composition, not interpolation or playback scheduling.

`tools/check_animation_sequence.py` compares the full original 440700 function
with only allocator/free replacements. 1,076 pairs cover every real archive
resource, paired with another resource with the same sample count; these are
codec tests, not claims that every pair is used by a game action. An additional
256 synthetic sequences cover two through four parts, zero rows/samples,
signed packed values, different field4 values, and wrapping field0/row IDs.
All 139,050 rows and 3,342,150 sample vectors matched bitwise. Report is local:
`artifacts/animation-sequence-oracle.json`. Use the same shared library as above:

```sh
.tools/vm-oracle/bin/python tools/check_animation_sequence.py media/extracted/app/MessiahD3D.exe media/extracted/app/pc build/native-host/libanimation.so
```

### CMP action resource preparation

`messiah_action_animations_build` connects validated `MessiahCmpAction` entries
with the animation archive. Call with zero capacities to get part/group counts
(-2), supply caller-owned arrays, then build. Empty actions return 0 and zero
counts. Discard arrays on failure. Keep CMP/archive bytes, part arrays and group
arrays alive and unchanged while using the groups. No original bytes are copied
into the repository. The size query validates serialized child spans but does
not resolve archive resources; the build resolves every referenced asset.

Consecutive children with equal threshold byte and class/flag filters share a
sequence. Each group retains the first child's fixed-point speed
`(percentage << 16) / 100`, sound ID, and filters, plus action flags. Interval
bytes follow 440a70 exactly, including its unusual accumulation of the entire
merged field0 after each part. A nonzero child byte5 writes the low accumulator
byte to range_end; zero writes accumulator minus one to range_start. This is
stored behavior, not yet an interpretation of the animation timing contract.
Sound IDs remain unresolved; no audio service is implied by resource loading.

`tools/check_action_animations.py` compares original 440a70 grouping and 440700
merging, replacing allocator/free, supplying independently expanded resources,
and substituting deterministic sound-lookup handles. All 1,165 CMP actions
passed (1,759 parts, 1,675 groups), with no missing archive resources. Group
metadata and merged headers match; payload composition is independently tested
by the sequence oracle. BobIdle 534 has three separate groups; BobDeposses 586
has one. The local report is `artifacts/action-animation-oracle.json`.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/animation.c native/src/action_animation.c native/src/cmp.c native/src/program.c -o build/native-host/libactionanimation.so
.tools/vm-oracle/bin/python tools/check_action_animations.py media/extracted/app/MessiahD3D.exe media/extracted/app/Messiah.cmp media/extracted/app/pc build/native-host/libactionanimation.so
```

Malformed/truncated child records, missing resources, capacity queries, merged
intervals and empty actions are covered by the sanitizer tests. The PS4 static
library builds. This stage does not execute SpawnAction, group selection,
transition state, interpolation, skinning, sound, or rendered actor animation.

### Animation group selection and shared random state

`messiah_action_animation_select` implements original 440910. A nonempty group
array consumes one value from the 439d30 PRNG, scales it by the exact original
binary32 constant, and chooses the first group whose threshold covers the
result and whose class/flag filters match. `UINT32_MAX` filters are wildcards.
No match returns success with `selected=SIZE_MAX`, and the skipped-group count
wraps into the actor ordinal byte. Empty input consumes no random value and
leaves that ordinal unchanged. Invalid arguments fail without mutation.

`MessiahAnimationRandom` is an explicit caller-owned snapshot of globals
4f70dc/e0/e4. `messiah_animation_random_next` requires a nonnull snapshot and
updates all three words modulo 2^32, returning the same 15-bit result as the
original. No default seed is supplied: 471c31..471c48 also adds the result of
41c120 to the first word during startup. Startup ordering and other random
consumers are not yet integrated. Callers must supply the combined actor/linked
actor class used by original 440a10; this selector does not walk actor links.

`tools/check_animation_selection.py` executes original 439d30 and 440910,
replacing only the diagnostic logger for unmatched groups. 8,192 PRNG outputs
and complete state updates, plus 4,096 selection/state/ordinal comparisons,
passed. Selection cases include 2,188 hits, 1,225 misses, 683 empty lists, and
256/257-entry lists exercising byte wrap. Evidence remains local in
`artifacts/animation-selection-oracle.json`. This proves selection from explicit
state, not playback, boot-state equivalence or rendered motion.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/animation.c native/src/action_animation.c -o build/native-host/libanimationselect.so
.tools/vm-oracle/bin/python tools/check_animation_selection.py media/extracted/app/MessiahD3D.exe build/native-host/libanimationselect.so
```

### Positive action transition state

`MessiahAnimationPlayback` and `messiah_animation_transition` implement the
nonnegative action-type path of 446710 after resources and the selected group
are available. The state retains borrowed current/previous action and group
references, fixed-point phase, previous frame, blend counters, current action
ID, model dirty flags, body radius/offset, and the actor Y-rotation matrix.
Action records must be validated 52-byte CMP records. Header radius and offset
are supplied explicitly. Inputs and state must not overlap.

When a prior group exists and its blend counter is zero, the transition records
its frame/group and initializes the two counters from the new action type.
Phase is preserved proportionally only when both action flags contain bit8;
otherwise it resets. Original signed/wrapping arithmetic and double truncation
are reproduced, including one-step phase wrap. Radius/offset updates use the
header defaults or the new action's percentage and signed adjustment factor.
A changed nonzero action rotation replaces the actor matrix using 420b80's
Y-rotation layout; the effect output also reports the rotation and radians.
The original model dirty bit is set.

Negative action types and missing/zero-length old groups required for phase
preservation fail atomically. This function does not load/select groups, execute
SpawnAction's eligibility gates, interpolate skeleton poses, or update rendered
geometry. The standalone playback state has not yet been attached to the actor
script dispatcher. Original negative action types use a separate 4475f0 path.

`tools/check_animation_transition.py` executes original 446710, supplying only
prepared resources, combined class and selected-group service results. Original
420b80 rotation runs unchanged. All 5,000 comparisons passed, including 2,500
phase-preserving transitions, 2,319 new blends, and 1,654 matrix rotations. Float
body offsets, rotation parameters and all twelve matrix components match
bitwise on the host. This does not establish PS4 libm runtime accuracy; only the
static-library cross-build is verified there. Local evidence:
`artifacts/animation-transition-oracle.json`.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/animation.c native/src/action_animation.c -lm -o build/native-host/libanimationtransition.so
.tools/vm-oracle/bin/python tools/check_animation_transition.py media/extracted/app/MessiahD3D.exe build/native-host/libanimationtransition.so
```

### Positive SpawnAction actor service and script dispatch

Type7 now resolves its signed immediate/local/global operand using the original
integer conversion and calls `MessiahScriptCalls.spawn_action`. Zero is a no-op
without requiring the service. The callback accepts the full uint32 result; it
does not silently truncate invalid/missing action IDs. ScriptCalls ctypes and C
initializers were extended. A sanitizer integration test executes a real type7
command through dispatch, actor service, selection and transition.

`messiah_actor_spawn_action` implements positive unconstrained action switching
using caller-prepared resources and shared animation state. It honors zero,
the state0x400000/positive-health guard, same-action behavior (including previous
ID assignment), and the original two-part class-mask gate. On a switch it runs
group selection and the real transition, publishes playback/random/ordinal,
updates actor current action and body fields, and sets actor_flags bit0x10000.
Previous action and group ordinal are explicit external fields corresponding to
actor+184/+16c. Linked-class collection and resource ownership remain caller
responsibilities. Prepared resources must outlive current/previous references.

Constraints at action+44, negative action types, missing resources, unmatched
groups or inconsistent initial playback fail without mutating actor state.
This deliberately avoids the original's partial writes/crashes on unavailable
services. Successful no-ops retain original previous-ID semantics. Constraint
handlers, negative types and host initialization are still required before a
complete SpawnAction implementation can be claimed. The existing actor probe
leaves the callback unset until animation resources and startup/snapshot state
are supplied; it still stops at Bob's action rather than fabricating playback.

`tools/check_spawn_action.py` compares 3,000 original 458d70 dispatch cases,
with original selection, PRNG, 446710 and rotation running. Only resource
preparation and linked-class lookup are supplied. 492 transitions and 2,508
no-ops matched actor/playback fields and PRNG state. Another 1,500 comparisons
verify operand conversion through original 458df2 with immediate/local/global
values including nonfinite/high-bit inputs. The operand-only stage uses a stop
hook because Unicorn can retain a translated block across earlier dispatches.
CallSub's 31 original-code cases still pass after the callback ABI extension.
Seven sanitizer tests, the host probe build and PS4 archive build pass.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/animation.c native/src/action_animation.c native/src/runtime.c native/src/program.c native/src/cmp.c native/src/model.c -lm -o build/native-host/libspawnaction.so
.tools/vm-oracle/bin/python tools/check_spawn_action.py media/extracted/app/MessiahD3D.exe build/native-host/libspawnaction.so
```

### Actor probe with owned animation resources

The host probe can opt into an explicit animation snapshot:

```sh
build/script-probe/messiah_script_probe media/extracted/app/Messiah.cmp --actor 1439 1 3 media/extracted/app/pc 1 2 3
```

After the game-counter snapshot, supply the archive directory and three unsigned
32-bit PRNG words. The probe logs its assumptions: phase/blend zero, identity
rotation, no linked actors and no scheduler or pose playback. It chooses the
initial group using the supplied PRNG, then shares that state across subsequent
SpawnAction calls. Original constructor 4456c8..44570d prepares the initial
action and selects its group; this probe follows those two stages but does not
claim to execute the complete constructor or reproduce boot-time random state.
The existing form without animation arguments still leaves that service absent.

The host owns archive buffers and caches each action's decoded views/groups for
the entire run. Cached entries are individually allocated, so references from
current/previous playback remain stable as new resources load. Every exit frees
the cache and archive buffers. The callback handles the original early no-ops
without unnecessarily looking up another action; unsupported paths still fail.

With counter3 and PRNG1/2/3, Bob initializes action534/group0, loads action586,
and transitions to586 with previous534, group0, phase0, blend3. His following
State operation also executes: 21 operations now complete before type18 at
CMP offset4852419 (command30/op37). Source BobGen.hxx identifies this as
`vector(_settoactorpos,TmpVector)`; actor world position is not initialized yet.
Report: local `artifacts/bob-with-animation.log`, expected exit1. Counter2 still
stops on the missing collision query26, and no-animation mode still stops at
SpawnAction after19 operations.

Seven sanitizer-backed integration/error scenarios passed: two PRNG snapshots,
legacy mode, counter2 branch, negative/overflow seeds, and missing archive.
Evidence: `artifacts/animation-probe-checks.json`. The seven native sanitizer
tests also pass. No executable PS4 package or physical-console test is implied.

### Actor constructor position stage

`MessiahActorPosition` and `messiah_actor_position_init` implement original
4455db..44564f. The caller supplies a real spawn point and a validated actor
header. For header type bit8, Y gains unsigned header radius minus signed header
body offset plus5; other types preserve Y. The resulting position is copied to
five slots corresponding to actor+18,+24,+30,+3c,+48. The view becomes valid only
on success. Nonfinite points and truncated headers fail without output changes.
This does not register the actor in the world, find collision geometry, or run
the following 442510 transform routine.

The CMP actor record is a definition, not a spawn position. Original callers of
4450e0 provide placement separately; e.g. 44205a..442091 consumes a runtime
pending record (position at+0, matrix at+0c). `InitActor` can create these through
440cf0; 442120 processes them when their owning scene is enabled and loaded.
The owned pending queue now reproduces construction and prepend order, but
script dispatch and actor instantiation from this queue remain unconnected.
No origin fallback was introduced in the Bob probe.

`tools/check_actor_position.py` runs the original constructor block without
hooks. 4,096 supplied positions/headers matched all60 output bytes, including
signed body offsets, large finite coordinates and signed zero. Evidence:
`artifacts/actor-position-oracle.json`. Native sanitizer tests cover malformed
headers/nonfinite points and error atomicity. PS4 compilation is separate from
physical execution.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/actor.c native/src/cmp.c native/src/program.c -lm -o build/native-host/libactorposition.so
.tools/vm-oracle/bin/python tools/check_actor_position.py media/extracted/app/MessiahD3D.exe build/native-host/libactorposition.so
```

Type18 handler45a100 resolves destination descriptor using44db10, operand
selector1 and u16 operation+8. Subcode15 branches45a300 and copies actor+18/1c/20
to its vector payload. Subcode26 branches45a510, resolves a scalar destination
using selector2 and u16 operation+4, then copies the source vector's Y bits to
that descriptor+4. These vector handlers are not yet native; global vector
payload ownership and parameter references also need to be preserved.

### Owned global vectors in the script probe

`messiah_global_variables_from_cmp` uses the same bounded owned-buffer layout
as actor locals, but accepts only the global program ordinal (owner_kind0).
Each type2/type5 descriptor contains a checked relative offset to its copied
12-byte payload. Scalars retain their bits. Capacity queries, overlap rejection
and failure atomicity follow the actor-local API. `messiah_actor_variable_vector`
works on either owned buffer; the historical type name does not limit its use
to actor locals. Actor-only initialization still rejects global ordinals.

The host probe now uses this loader for globals and the actor loader for locals
in both probe modes. It no longer copies descriptor tables without vector
payloads. Scalar execution still receives the table prefix and count; future
vector execution must retain the complete buffer size as well. Current script
behavior is unchanged: Bob stops at type18 after21 operations with the explicit
animation snapshot, or at collision query26 in counter2 mode.

Original 4b41f0..4b416c relocates the global table's vector payloads. The new
`tools/check_global_variables.py` executes that loop with a bounded stream
provider replacing 424b50. All413 variables and25 vectors (3,604 bytes total)
match after pointer normalization; independent copies preserve the source.
Actor-local regression still matches267 actors,2,855 variables and171 vectors.
Reports: `artifacts/global-variables-oracle.json` and
`artifacts/actor-variables-after-global.json`. Seven sanitizer tests, scalar
program266 for100 invocations, both Bob branches, host build and PS4 archive
build pass. Vector opcodes and authentic level spawn placement remain pending.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/actor.c native/src/cmp.c native/src/program.c -lm -o build/native-host/libvariables.so
.tools/vm-oracle/bin/python tools/check_global_variables.py media/extracted/app/MessiahD3D.exe media/extracted/app/Messiah.cmp build/native-host/libvariables.so
```

### Vector position and component operations

`messiah_vector_operation` implements type18 sub15 (actor position into vector)
and sub25/26/27 (vector X/Y/Z into scalar), using owned local/global buffers and
the active six-byte CallSub parameter table. Descriptor resolution follows
44db10: global selection uses `selector << 4`, including when testing a mapped
parameter's kind. Source selector1 reads operation+8; component destination
selector2 reads operation+4. Copies preserve all bits, including signed zero and
NaN payloads. Position reads require an explicit valid `MessiahActorPosition`.

The bounded implementation rejects unsupported subcodes, malformed offsets,
out-of-range indices, immediate parameter destinations and nonscalar component
destinations without writes. Parameter indices outside0..65535 fail rather
than reproducing unsafe original wrapping/access. These are supported vector
operations, not a complete vector VM.

`MessiahScriptCalls.vector_operation` receives the active mutable scalar scope,
so nested calls expose their own parameter table. The host callback verifies
its local/global tables against the owned buffers. It deliberately supplies no
position until world placement is established; Bob still completes21 operations
and reports `actor world position not initialized` at sub15. The previous
unsupported-op stop has become a specific missing-state stop. No origin or
synthetic placement is substituted.

`tools/check_vector.py` executes original45a100,44db10 and all four handlers
without hooks. All4,096 cases passed, including2,730 parameter cases, all source/
destination table combinations and arbitrary IEEE bit patterns. Full tables and
payloads are compared after pointer normalization. Local evidence:
`artifacts/vector-copy-oracle.json`. Sanitizer tests execute type18 through the
runtime callback and verify position/component copies and malformed/missing
state failure. The seven native tests, CallSub31 cases, scalar266 for100 calls,
Bob's expected missing-position stop, host probe and PS4 archive builds pass.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include native/src/vector.c native/src/actor.c native/src/cmp.c native/src/program.c -lm -o build/native-host/libvector.so
.tools/vm-oracle/bin/python tools/check_vector.py media/extracted/app/MessiahD3D.exe build/native-host/libvector.so
```

### Authentic 3DX startup metadata supplied to the actor probe

Scene loading480fc6..481018 reads each set's128-byte3DX header. With scene
record bytes20 and21 enabled,481091..4810c1 copies header+112/+116/+120 into
shared startup position71530c/10/14 and records its scene entry715308. The X
sentinel is **-1**, not zero (constant80da40). A runtime scene override at4f74d8
can replace those scene flags; save/transition state can also replace the point.
The scene inventory identifies S1R4.3dx as city1.scn's default marked start set.

The InitActor negative-position branch45ed70..45eda8 passes71530c to4450e0.
This explains why the CMP actor definition itself has no position. Startup,
level selection and saved-state restoration are not fully implemented, so the
host probe accepts an explicit set selection rather than guessing a scene:

```sh
build/script-probe/messiah_script_probe media/extracted/app/Messiah.cmp --actor 1439 1 3 media/extracted/app/pc 1 2 3 media/extracted/app/pc/3dxprj/S1R4.3dx
```

`messiah_3dx_spawn_point` reads this header metadata:0 for a finite point,1 for
X=-1 without output changes,-1 for invalid/truncated/nonfinite input. It does
not validate the entire mesh or choose a scene. The optional final probe path
loads128 bytes and applies the verified actor position initializer. Existing
CLI forms still leave position unknown. `check_spawn_point.py` compares all319
local headers to original481091..4810d1 without hooks and inventories the eight
SCN files' marked sets. All319 metadata copies match. Local report:
`artifacts/spawn-point-oracle.json`.

Bob now starts from(-570.757080078125,190.0872802734375,6310.77978515625), with
constructor-adjusted Y225.0872802734375. His position and altitude vector copies
both execute:23 operations complete, then query26(mask8192) at command33 fails
because world collision state is absent. This counter3+explicit-placement run
is a diagnostic scenario, not proof of the original game's boot sequence.
Evidence: `artifacts/bob-with-spawn-point.log`, expected exit1. Native sanitizer
tests cover sentinel/zero/truncation/nonfinite inputs, and sanitized probe runs
cover real metadata, unknown position and missing file. Host and PS4 archive
builds pass. World registration, active collision material and rendering remain
separate next steps.

### Explicit constructor ground snapshot in the probe

An optional final `ground-owner-flags` unsigned 16-bit value enables a ground
query against the selected spawn set before the actor script runs:

```
build/native-host/messiah_script_probe media/extracted/app/Messiah.cmp --actor 1439 1 3 media/extracted/app/pc 1 2 3 media/extracted/app/pc/3dxprj/S1R4.3dx 0
```

The actor's initial foot radius and vertical offset come from its header through
`messiah_actor_core_from_header`. The constructor clears the horizontal offsets;
its third position slot corresponds to original actor+0x30. This command supplies
owner flags zero as an explicit diagnostic input, not a decoded SCN property.
The scene is fully decoded, scratch capacity is bounded, and an action that
bypasses ground checking is rejected. Query 26 reads the resulting snapshot.
Existing invocations without this argument retain the old unavailable-query
behavior. No scheduler, animated poses or actor displacement are implied.

For Bob/S1R4, the selected initial shape has foot radius 30 and offset (0,0,0).
One scene query produces a real miss and zero material. The script now passes
query 26 and stops at query 3, mask 510, command 34 (23 completed operations).
Local log: `artifacts/bob-initial-ground.log`. Seven sanitizer tests pass; the
probe's ground/legacy/invalid-flags/missing-file paths were also checked under
sanitizers. Actor core comparison passes 2213 original-code cases, including
165 real headers (`artifacts/actor-core-ground-oracle.json`).

### Owned AI constructor state

`messiah_ai_init` creates the original 444-byte AI record and its owned 64-byte
initial group, copying header-defined fields without importing original pointers.
The inline group replaces original record+0x17a; that pointer slot remains zero
and must never be interpreted as a host address. Initial mode and previous mode
are both 14; group-enabled byte +0x178 is one. Header type must have bits 0x18.
The caller supplies a world serial; this function does not alter a global ID
counter. Invalid/no-AI inputs preserve output. This is constructor state only.

`tools/check_ai_init.py` compares all record bytes and the zeroed group against
original 442b74..442c55, executing 4b82f0 with only its allocation replaced by an
owned buffer. It normalizes the group pointer and checks the original serial
increment separately. All 2133 cases pass, including 85 real AI-bearing headers.
Local report: artifacts/ai-init-oracle.json. Native sanitizer tests and PS4 static
archive build pass. The isolated actor probe initializes this state with explicit
serial zero; it still stops at unimplemented AIupdateAIvars (208).

### AI group calculations

`messiah_ai_group_statistics` implements original 4b8530 and 4b8660, including
the attachment-strength helper 4b8590. A caller-owned world list uses bounded
indices for attachment and group chains. It produces health, strength and
ally/enemy balance without modifying the world; outputs commit together.
Every entry in this AI world list requires valid AI. Traversal budget bounds
cycles and repeated attachment visits; invalid indices, nonfinite distance,
zero divisors and signed division overflow fail without output changes.

The arithmetic retains original uint32 wrapping and signed division, strict
attachment-distance comparisons, the zero-strength type-0x10 rule, class masking
with 0xffff9fff, and balance 10000 when no enemies qualify. The group divisor
comes from its stored count+1, rather than silently recalculating membership.
The caller remains responsible for constructing the original world/group links.

`tools/check_ai_group.py` executes both original functions and their real
attachment helper without hooks. All 2048 generated world snapshots pass,
including 1426 non-default balances. Invalid-index, cyclic-chain, budget and
zero-divisor checks preserve output; native fixtures also run under sanitizers.
Local report: artifacts/ai-group-oracle.json. This verifies these calculations,
not the full AIupdateAIvars call or target lifecycle. The Bob probe still stops
at call 208 pending the remaining update and runtime wiring.

### AIupdateAIvars with explicit world/target inputs

`messiah_ai_update` implements the original 4b9850 update over the owned AI world
snapshot. It calculates health percentage with the original extended-precision
arithmetic/double-to-integer conversion, computes group statistics using the new
health, evaluates target strength, updates group target position/direction/distance,
decays field 0x6c, increments counters, copies current mode to previous mode, and
applies the class-dependent reset. It returns a proposed state plus the index of
a target whose time counter must be reset; callers commit those effects together.
Self-target reset happens before the caller's own increment, matching the original.

Targets use explicit indices; scratch descriptors temporarily expose the new
health during group traversal. The scratch leader pointer is restored on both
success and failure. Invalid references/capacities, exhausted traversal budget,
nonfinite geometry and zero header health fail without changing the output. The
world array currently represents the AI world list; a full registry and shared
group ownership still need integration. The update does not acquire targets.

`tools/check_ai_update.py` executes the complete original function and its group,
attachment and distance helpers without hooks. All 2048 randomized snapshots
match normalized record/group bytes, including 1251 target resets. Inputs remain
unchanged, and failure preserves output. Local result: artifacts/ai-update-oracle.json.
Seven ASan/UBSan tests, 31 CallSub ABI regression cases and the PS4 archive pass.

Script call 208 invokes the new `MessiahScriptCalls.ai_update` callback. The host
probe supplies its explicitly isolated one-actor world and commits the returned
AI state. Bob now completes 24 operations and stops at call 201, AIcheckfortarget,
command 45 / operation 59. Log: artifacts/bob-ai-update.log. This is not a full
scene population, scheduler or physical-console run.

### Target-check timers

`MessiahAITimers` is an owned, capacity-bounded equivalent of the actor+0x220
linked list. `messiah_ai_timer_get/set` retain 32-bit call keys, first-match
lookup/update semantics, missing deadline -1, and insertion at the head. They
never allocate or import original pointers; invalid input/capacity failure
preserves state. `messiah_ai_target_check_due` implements the original signed
comparison: deadline < signed actor active time, or a nonzero force byte. Equal
time is not due; an empty timer table is not equivalent to a deadline of zero.

`tools/check_ai_timers.py` compares 2048 updates, lookups and target-check gates
against original 44d910, 44d8d0 and the initial branch of 4b79b0. Only list-node
allocation is hooked; the gate stops before scheduling/RNG. All comparisons
pass (66 original allocations), including high-bit keys, signed time extremes,
equality and force bytes. Native tests cover capacity failure and malformed
state atomically. Local report: artifacts/ai-timers-oracle.json. Seven sanitizer
tests and the PS4 archive build pass.

Call 201 is not yet enabled: after this gate, original 4b79b0 samples 4c8bd0,
sets a new deadline, and either calls 4b7ab0 immediately or queues it through
4b7870. A correct port still needs these scheduling and target-search stages;
Bob remains at the previously reported operation 59.

### Deferred AI work queue

`MessiahAIWorkQueue` implements original 4b7870 insertion and 4b7910 single-item
processing using owned actor/kind tokens. Jobs are unique by actor, regardless of
callback kind: duplicate insertion preserves the old argument and kind. New jobs
prepend, while processing removes the oldest item, giving FIFO execution. A job
whose actor is absent from the explicit live AI list is dropped without running.
A live job requires an implementation callback; missing/failed callbacks preserve
the queue. Callbacks must not mutate the queue. No original code pointers are used.

`tools/check_ai_queue.py` compares 4096 mixed operations with original queue code,
including 1337 processing steps and 641 callback invocations. Allocation/free and
job callbacks are substituted; list traversal, deduplication, FIFO selection and
live-actor filtering run in the original. All states and callback sequences match.
Local report: artifacts/ai-queue-oracle.json. Native sanitizer tests also cover
capacity, duplicate insertion at capacity, budget exhaustion and callback failure.
All seven tests and the PS4 static archive build pass.

This provides queue mechanics, not target selection or a scheduler tick. Call 201
still needs its jitter/deadline update and real 4b7ab0 search implementation before
it can be exposed as a functioning engine service.

### Target-check scheduling decision

`messiah_ai_target_schedule_prepare` combines the verified timer gate with the
original deadline calculation. A due check advances the CRT state using
`state * 214013 + 2531011` modulo 32 bits, extracts bits 16..30, and computes
signed jitter with the exact original float constants. This state is separate
from the three-word animation RNG. It adds jitter to the signed, wrapped sum of
actor time and interval, rounds to double, then applies the original integer-bit
conversion. Skipped checks consume no randomness. A nonzero force byte selects
immediate execution; other due checks request queued execution.

The function only prepares a result and preserves the timer table. The caller
must commit its deadline/RNG and perform or queue the search together. This
keeps future capacity/error handling from leaving an advanced deadline without
an accepted search. It does not yet enable call 201 in the probe.

`tools/check_ai_schedule.py` executes original 4b79b0 through real 4c8bd0 and
4dd3f5 randomness and the real timer write, substituting only allocation. It stops
before either search-dispatch path. All 4096 cases pass, with 2496 due decisions
and 1681 forced decisions, including signed wrap and equal-time cases. Local
report: artifacts/ai-schedule-oracle.json. All seven sanitizer tests and the PS4
archive build pass. Target selection/visibility and scheduler integration remain.
