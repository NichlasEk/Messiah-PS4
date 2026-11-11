# Native audio checkpoint

The prototype now plays original local sound data on Linux SDL and native PS4
SceAudioOut. The same C mixer feeds both backends at 48 kHz, signed16 stereo.
This is a first audio integration, not original sound-engine parity.

`messiah_audio.h` provides bounded RIFF/WAVE PCM decoding, archive index lookup,
and 32 concurrent voices with linear resampling, independent left/right gains,
looping, stop handles, pause and saturated mixing. Sources may be mono/stereo,
unsigned8 or signed16 at 1–192 kHz. Unknown RIFF chunks are skipped with padding;
malformed, truncated and compressed WAVs fail explicitly. Bytes are borrowed;
callers retain them until all voices stop. The caller serializes mixer access.
Archive names compare case-insensitively with either slash. All IDX entries are
range-validated and the first matching name wins; duplicates exist in the corpus.

The playback bank lazily seeks selected WAVs in seffx/espeek DTA archives.
No extraction or conversion is needed, and the archives are not loaded
wholesale. Cache ownership is bounded to64entries/64MiB; one incoming WAV can
use an additional bounded64MiB while loading. Live voices pin their sample
bytes until retirement. File I/O runs outside the audio callback/device lock. SDL uses an audio callback/device lock. The PS4 backend uses
a dedicated ScePthread, mutex and 512-frame SceAudioOut submissions, with checked
startup/output and explicit shutdown/join before freeing sample storage.

Current prototype events:

- Quiet looping City1 ambience.
- Four Bob footstep variants, selected by the original variant-selection primitive
  every 70 grounded travel units.
- Four wing variants, selected by the same primitive on a successful jump.
- Bob landing reaction when grounded after that jump.
- Pause produces silence and retains playback cursors.

These event mappings remain prototype choices. Original sound IDs and variant
choice are now decoded; action keyframes and script scheduling remain separate. Material-specific footsteps,
pitch variation, spatial attenuation, reverb, sound-manager ownership by actors/scenes
and Ogg music remain to implement. VM decoding/dispatch and variant choice now
feed the owned playback bank described below. This is not full original sound
manager/spatial/timing parity.
`MESSIAH_NO_AUDIO=1` disables audio in the PC prototype for graphics-only checks.
Otherwise missing assets or a failed audio device cause explicit startup failure.

## Verification

```sh
cmake --build build/viewer-host -j2
ctest --test-dir build/viewer-host --output-on-failure
python3 tools/check_audio.py build/viewer-host/messiah_audio_probe media/extracted/app
```

All 480 effect WAVs and 1,102 speech WAVs parse and have matching frame count,
rate, channels, bit depth and complete PCM hashes against Python's independent
`wave` reader (63,572,477 source frames total). The native probe also resamples
the first 512 output frames of each asset. Synthetic tests cover malformed WAVs
and archive ranges, exact sample values, resampling, loop boundaries, pause,
capacity, stale handles, pan gains and saturation. Eleven host tests pass both
normally and under ASan/UBSan. The sanitized PC 360-tick demo passes with dummy
SDL audio; graphics-driver leak detection remains disabled as before.

PC and the exact OpenOrbis SELF also passed 360-tick demos with real audio
output recorded from a temporary isolated PulseAudio/PipeWire null sink.
Both recordings contain substantial nonzero signal. This verifies delivery to
the host audio server, not physical speakers or a physical PS4. The test sink
was unloaded, recorder/emulator stopped and play-demo marker removed afterward.
Only the test application's audio stream was routed to the temporary sink.

Local evidence: `artifacts/audio-corpus-comparison.json`,
`audio-pc-loopback.json`, `audio-native-loopback.json`, `audio-native-app.log`,
`audio-pc-run.log`, `audio-asan-tests.log`, and `play-audio-asan-01.log`.
Both demos require four sound events and nonzero mixer output, as well as the
existing movement/framing assertions. Event counts are deterministic; audio
frame counts depend on elapsed wall time and are not a game clock.

The final tested SELF SHA256 is
`b0d5002f9d5fb1023f0333c16f95b8c94b054d3a9061668486ec3fff5a6e1b1f`
at the first audio checkpoint. The subsequent variant checkpoint is below.
Original WAVs, recordings, binaries and generated reports remain local/ignored.
No PKG or physical-console audio result exists yet.


## Original sound IDs, VM operations and variant choice

Section0 of CMP is the original sound table: 1,954 packed264-byte records copied
by4b2ebb into717c78. Sound ID is the table ordinal, as used by48a652's264-byte
stride. `messiah_cmp_sounds` validates the whole CMP and bounded names before
publishing its borrowed table span. Of1,831 nonempty names,1,830 resolve in the
supplied effect/speech archives. ID741 names an absent file; do not silently
replace it. The remaining123 slots are empty. There is no complete-coverage claim.

`messiah_script_sound_decode` and VM dispatch now cover operation types5 Sample,
44 SampleStop,57 SampleVolume and77 SamplePlaying. These are top-level operation
types, not subcodes of Call4. Each requires an explicit known audio state:
1 enabled,2 explicitly disabled,0 unknown/unavailable (error). Disabled audio
skips operands like the original. Enabled operations resolve original scalar
operands and raw variable+4 tokens via the actual44db10 reference semantics.
A negative signed word8 selects the current actor's position for5/44/77.
Position tokens are serialized/owned references, never native pointers.

SamplePlaying clears actor core flag0x4000000 before decoding/querying and sets
it on a positive result, including the original clear when audio is disabled.
The owned world-script bridge forwards the sound services and applies that
flag through its existing Direction service. Missing services fail explicitly;
there is no invented playing state. This is the wait-flag stage, not a scheduler
that automatically suspends/resumes scripts. Earlier writes remain on failure.

The decoder matches16,384 original-x86 cases (4,096 per operation), executing
the original scalar/reference resolvers and hooking only terminal audio calls.
Tests include local/global operands, parameter redirects, actor/variable
positions, audio gating and exceptional scalar bit patterns. Native VM and world
integration tests cover callbacks, partial failures, disabled audio and wait flags.

`messiah_sound_select` implements selection48ab1f..48ad1a, after the separate
delay/availability gates. It uses supplied class masks, explicit percentage draw,
linked first alternatives, subsequent contiguous alternatives, thresholds100/200,
class0x6000 filtering, previous-selection avoidance, byte122 override and mode2.
Unsafe links and exhausted traversal fail without changing the output. All8,192
original comparisons pass, using synthetic groups and original CMP descriptors.
This function does not allocate voices, resolve actor classes, schedule delays,
load audio or publish selection history for a caller.

The prototype now caches the sound table and ten WAVs, and calls this selector
for footsteps and wing sounds. It uses the existing recovered439d30 RNG with an
explicit independent prototype snapshot{1,2,3}, maskUINT32_MAX, mode0 and owned
previous selections. This is not the original shared animation/audio RNG timeline
or recovered startup seed. Event timing remains the prototype's travel/jump
mapping. The subsequent script-to-playback/ownership integration is below.

Reproduce the oracle checks with the local pefile/Unicorn environment:

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/runtime.c native/src/program.c native/src/cmp.c native/src/model.c \
  native/src/collision.c native/src/collision_math.c native/src/game.c \
  native/src/sound_select.c -lm -o build/native-host/libsound-dispatch.so
.tools/vm-oracle/bin/python tools/check_sound_dispatch.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libsound-dispatch.so
.tools/vm-oracle/bin/python tools/check_sound_select.py \
  media/extracted/app/MessiahD3D.exe media/extracted/app/Messiah.cmp \
  build/native-host/libsound-dispatch.so
python3 tools/check_sound_catalog.py media/extracted/app \
  build/native-host/libsound-dispatch.so
```

Final variant SELF SHA256:
`dfa823495dcfc25753e4858c266fe41a95137549f0db285963844f989cbe659d`.
The exact artifact passed360ticks in shadPS4 with native_audio_demo=PASS and
native_play_demo=PASS. PC and native loopback recordings pass; movement endpoint,
animation counts and camera coverage are unchanged. The PC log records4events /
2variant selections. Twelve host tests pass normally and under ASan/UBSan;
the sanitized PC360tick demo also passes (SDL dummy, driver leak check disabled).
Local evidence: sound-dispatch-oracle.json, sound-selection-oracle.json,
sound-catalog.json, sound-final-*-tests.log, sound-variants-*-loopback.json,
sound-variants-native-app.log and play-sound-variants-asan-01.log in artifacts/.
The emulator logs guest exit0, followed by its own process.cpp SIGTRAP on exit;
this does not negate the guest demo result. Core dumps were disabled in the test
launcher. No physical-console or complete-game proof is implied.


## VM-to-playback ownership checkpoint

VM Sample/Stop/Volume/Playing callbacks now connect to the same bounded playback
bank used by the prototype. It can load any supported original WAV referenced by
the sound table, rather than a fixed list of ten preloaded clips. Misses and
unsupported requests fail explicitly and preserve existing voices. The missing
ID741 resource remains a real error when requested.

`play_audio_script` and `play_audio_script_playing` accept a
`PlayAudioScriptContext` with explicit class/mode/RNG snapshots. Set
`MessiahScriptCalls.sound_context` separately from its general context so other
engine services and Direction/wait flags retain their own state.
`messiah_world_actor_run_script` publishes its actual native owner handle and
current actor/vector position into sound requests. Raw variable reference
provenance (local/global/immediate and index) is retained before relocation.
This resolves equal local/global vector offsets to their correct owner buffers,
including vectors modified earlier in a script. Immediate raw tokens still
require an explicit external resolver and are never cast to native pointers.

Typical world binding uses a nonprototype bank:

```c
PlayAudio *audio = play_audio_create_ex(app_directory, 0);
/* Check audio and attachment results; retain snapshots for the whole call. */
play_audio_attach_world(audio, world);
PlayAudioScriptContext audio_context = {
    .audio = audio, .class_mask = resolved_actor_class,
    .mode = game_mode, .random = shared_animation_sound_random
};
external_calls.sound_available = 1;
external_calls.sound_context = &audio_context;
external_calls.sound = play_audio_script;
external_calls.sound_playing = play_audio_script_playing;
```

The host supplies the resolved class snapshot (including relevant linked actors)
and shared RNG; the bank does not invent their lifecycle. Once per owned frame,
call `play_audio_update(audio, ticks)` for retirement/positive-delay countdown,
and publish live actor motion with `play_audio_actor_moved`. A registered world
sink automatically stops/releases actor-owned sounds on removal, and world/audio
can be destroyed in either order. Detachment unregisters that sink. Prototype
owner tokens occupy a separate namespace and cannot be attached to a real world.
This native cleanup contract is not a claim of complete original actor-deletion
sound semantics.

The active instance list is newest first, as in48a77a. `messiah_sound_control`
reproduces the original first-match controls over supplied snapshots:

- Volume matches sound ID and actor owner. Its integer transformation wraps to
  signed16 before clamping40*volume-4000 to[-4000,0] centibels. PCM gain uses
  `10^(centibels/2000)`. A zero volume request on an already started buffer
  stops it; a zero initial volume still starts at-4000centibels.
- Actor Stop matches ownership for spatial sounds; original nonspatial Stop
  selects the first matching ID regardless of owner. Position Stop uses the
  original strict Manhattan distance threshold. Stop flags/owner clearing match
  the original, and actual PCM output stops immediately.
- Playing observes instance metadata until the explicit cleanup stage, including
  the original distinctions caused by owner clearing. Natural completion releases
  the cache pin at the next cleanup; stopped/completed handles cannot mute a
  subsequently reused mixer slot.

Complete48a150/48a280/48a330/48a400 control comparisons pass20,480cases, including
signed wrapping, multiple owners, ordering, epsilon/NaN branches and exact
represented state. Only the low-level buffer-stop function is hooked in that
oracle. Reproduce with:

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/sound.c -lm -o build/native-host/libsound-controls.so
.tools/vm-oracle/bin/python tools/check_sound_controls.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libsound-controls.so
```

The live PC/PS4 prototype now sends its four diagnostic sound events through
actual VM commands and this bank. Their movement-driven timing remains
prototype behavior. Ambient sound has a world owner0 and survives Bob's reset.

For an isolated real-device audio path check, PC supports
`MESSIAH_AUDIO_SCRIPT_PROBE=1`; the SELF uses an empty
`/app0/sound-script-check` marker. This executes VM play/query/volume/query/stop/
query commands, waits for actual mixer progress, verifies wait flags and performs
cleanup, then exits. Remove the marker for interactive operation. It does not
run the original whole-level script scheduler.

Final SELF SHA256:
`0c7c2bbdee577a246712ed97e2459983baec949757a773d9c7fdae676f7b5c09`.
The exact artifact passes both native_script_audio=PASS and the separate360-tick
native_audio_demo/native_play_demo checks in shadPS4. Private null-sink recordings
contain sound in the VM probe and the movement demo on both PC and emulator.
Thirteen host tests pass normally and under ASan/UBSan. Tests cover actual VM-to-
PCM gains, simultaneous owners, cache eviction across66sample names, missing
assets, capacity, positive delay, stale/reference-safe cleanup, namespace-safe
vector positions and both world/audio destruction orders. The sanitized PC demo
also passes. Local logs are `artifacts/sound-binding-*` and
`artifacts/play-sound-binding-asan-01.log`.

Remaining limits: negative delay modes and nonzero Sample parameter require more
original semantics and currently fail. Original speech replacement, automatic
full-world class collection, action/scene/frame scheduling, random pitch,
distance/pan/reverb and Ogg music remain incomplete. Spatial metadata is used
for ownership/control, while output is nominal-rate stereo. Captured host output
is not physical-speaker or physical-PS4 validation; no new PKG exists.

## 2026-11-11: original delay admission and failure ordering

Fixed the playback adapter's positive cooldown ordering: original48a6cd reloads
the countdown before variant selection and resource loading, so a failed attempt
still consumes its cooldown. The adapter previously reloaded only after a voice
started. A VM-to-mixer regression now verifies that a failed position resolution
blocks immediate retry and permits playback again after the countdown expires.

`messiah_sound_admit` reproduces48a6b6/48a96f admission, including signed-negative
countdowns and forced admission, given an explicit low-level manager resource
presence snapshot. An unknown snapshot fails for negative countdowns; the live
adapter still lacks that manager binding and does not substitute SamplePlaying's
actor metadata. Negative reload values and nonzero Sample parameters remain
unsupported in playback. Speech's actor-specific countdown override is separate.

`tools/check_sound_delay.py` compares218,452 cases against original x86, covering
every16-bit countdown, present/absent manager resources and forced admission.
Only the manager-presence call is hooked; execution stops before selection or
playback. Evidence: `artifacts/sound-delay-oracle.json`. All13host tests pass both
normally and with ASan/UBSan/LeakSanitizer. LeakSanitizer required execution
outside the ptrace sandbox; the final `sound-delay-asan-tests.log` is successful.
OpenOrbis static libraries compile; the previously tested SELF is preserved.
No new emulator or physical-console execution is claimed for this change.

## 2026-11-11: negative delays connected to resource presence

Negative countdowns now work in the playback bank. Original419400 first resolves
the requested sound ID through4193c0, then searches the active-buffer list for
that resource pointer. It does not compare actor ownership, position, filename,
or remaining countdown magnitude. The native adapter uses selected sound IDs as
resource identities, validated against nonempty catalog ordinals at bank creation.
Different IDs can share cached PCM without sharing this gate. A root selecting a
different variant does not itself become a registered resource.

`messiah_sound_resource_present` reads the owned started-voice snapshot under the
device lock. Stopped/finished voices remain represented until `play_audio_update`
retires them; owner removal retires its voices immediately. This is the explicit
native lifecycle, not proof of original whole-frame retirement timing. The query
matches original list membership for supplied snapshots, without replacing it
with actor-level SamplePlaying or instantaneous mixer cursor status.

`tools/check_sound_resource.py` passes8,192 comparisons running original419400
and4193c0, hooking only the virtual active-list getter. Tests cover absent
resources, sentinel/null/circular lists and multiple buffers per resource.
The original full manager/backend is not emulated. Evidence is local in
`artifacts/sound-resource-oracle.json`.

All13host tests pass normally and with ASan/UBSan/LeakSanitizer. Added VM-to-PCM
cases cover cross-owner blocking, same-WAV distinct IDs, negative countdown
persistence, natural completion, stop-before-cleanup, owner removal, linked
variant identity and rejection of duplicate catalog IDs. OpenOrbis static
libraries compile. Logs: `artifacts/sound-negative-{host,asan}-tests.log` and
`sound-negative-ps4-build.log`. The previously tested SELF remains unchanged;
there is no new emulator or physical-console result for this checkpoint.

Current next limits: nonzero Sample parameter, actor-specific speech replacement
and countdown override, original frame ordering, spatial output and music.
Negative-delay admission no longer fails merely because the countdown is signed.

## 2026-11-11: Sample duration and speech replacement

Nonzero Sample parameters now work. Original48a7e7 stores low16 bits at sound+202;
48ada0 decrements any nonzero value modulo16 and on reaching zero clears loop
and sets stopping. Thus zero disables the timer, while -1 expires after65535
manager ticks. Native `messiah_sound_duration` handles explicit tick batches up
to the first zero. Original spatial branch48b201 then stops a still-playing
buffer; nonspatial48af40 does not stop its buffer on this transition. The adapter
preserves this distinction instead of inventing a universal timeout.

Speech is selected-record byte123. Before admission,48a67d compares actor+16e
with root+136 (previous selection), and when they match overwrites the root
countdown with actor byte+16d. After selection,48a6e9 stops the actor's previous
nonzero speech ID with existing SampleStop semantics, then stores the selected
ID's low16 bits and selected reload's low8 bits. These writes occur before WAV
loading, even if loading fails. Selection history/RNG now likewise commit before
resource loading, matching the recovered order.

The bank owns bounded speech states for up to4096 native owner tokens, initialized
to zero on first speech use, freed on owner removal and bank teardown. A selected
speech variant also creates state when its root is not speech. Spatial previous
speech stops only for its matching owner; nonspatial Stop retains the original
owner-independent behavior. Actor identity is supplied even for a Sample using
an explicit vector position. `play_audio_update` advances speech byte countdowns
with explicit ticks, corresponding to the decrement observed at463020. This
does not recover original actor scheduling, inactive-actor cadence, or speech
state copying during possession. Those remain world-integration work.

Validation: `tools/check_sound_speech.py` passes65536original-x86 duration cases,
8192speech transitions (including absent actor, zero ID, byte truncation and
nonboolean speech flags), plus4expiry branch cases. The speech terminal Stop
and backend calls are hooked; spatial coordinate updating is excluded from the
expiry branch test. This proves the represented transitions, not full backend
or frame timing. `artifacts/sound-speech-oracle.json` records these boundaries.

All13host tests pass normally and with ASan/UBSan/LeakSanitizer. VM-to-PCM tests
cover positive/negative duration, zero-tick cleanup, spatial versus nonspatial
expiry, speech replacement across owners, repeat gating, failed replacement
loading and owner teardown. A test initially overlooked another actor's shared
root cooldown; the corrected test verifies that skip before advancing ticks.
Logs: `artifacts/sound-speech-{host,asan}-tests.log`. OpenOrbis static libraries
build (`sound-speech-ps4-build.log`); previously tested SELF remains unchanged.
No new emulator, package or physical-console execution is claimed here.

Next: connect these owned services to original world frame/actor scheduling,
including speech-state transfer/reset on possession; then opening-scene actor/
action integration, spatial sound output and music. Earlier unsupported-Sample
and speech-replacement limits above describe superseded checkpoints.

## 2026-11-11: world-owned speech and linked-actor update

Correction to the previous next-step note:43c4fd is inside particle spawning/
copying around43af10, not an actor possession routine. The overlapping offsets
16d/16e in that particle layout do not establish actor speech transfer. Likewise
43deca is not actor speech initialization evidence. Do not implement possession
or reset rules from those offsets. Actual possession leads include44cb4e body
geometry copying and attachment4479b0, already identified in SCRIPT-RUNTIME.md.

Attached playback banks now access `MessiahWorldActor.speech` through the actual
native owner handle. A speech request mutates that actor's state directly, and
audio shutdown/recreation leaves it intact. New owned actors start with zeroed
state as part of native allocation; this does not establish every original
initialization, cloning, save/load or possession path. Unknown actor handles
fail instead of allocating detached speech state. Standalone/prototype banks
retain their bounded local state. Attaching a bank that already has standalone
speech state fails explicitly rather than silently migrating it.

`messiah_world_actor_step_speech(world, root, budget)` implements the actor
463020..463058 countdown stage over the supplied230 attachment chain, once per
member. It saturates byte countdowns at zero and preserves speech IDs. A full
validation pass rejects unknown links, cycles and exhausted budgets before any
mutation. This is one actor-update stage, not a world scheduler; callers must
supply the correct active root and invoke it once at the recovered frame stage.

`play_audio_update` continues buffer retirement, sound-duration and global-delay
work. It no longer ticks world-owned speech, preventing device/mixer updates from
advancing actor state. Standalone banks keep explicit diagnostic speech ticking.
World destruction still stops owned voices and invalidates the bank binding;
audio destruction first detaches safely without erasing actor speech.

`tools/check_world_speech.py` runs original463020..463058 without hooks for8192
chains/130960actors, comparing complete surrounding record bytes. All256byte
countdowns are covered. `artifacts/world-speech-oracle.json` records the scope.
All13host and ASan/UBSan/LeakSanitizer tests pass. Expanded world VM->bank->PCM
tests cover live actor ownership, no double ticking, linked chains, invalid/cyclic
chain atomicity, repeat gating, replacement, audio recreation and both teardown
orders. The new3actor fixture initially needed a larger registry allocation
limit; final tests run fresh successfully. OpenOrbis static libraries compile.
Logs: `artifacts/world-speech-{host,asan}-tests.log`, `world-speech-ps4-build.log`.
No new SELF/emulator/PKG/physical-console result. The actual full actor scheduler
and possession remain unimplemented; this checkpoint supplies a verified stage.
