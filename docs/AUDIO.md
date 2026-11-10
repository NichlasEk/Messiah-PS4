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

The prototype reads ten selected WAVs by seeking in seffx/espeek DTA
archives. No extraction or conversion is needed, and the archives are not
loaded wholesale. SDL uses an audio callback/device lock. The PS4 backend uses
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
and Ogg music remain to implement. VM decoding/dispatch and variant choice are now
implemented as described below; the complete original sound manager is not yet
connected to the playback backend.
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
mapping. Complete script-to-playback sound ownership is the next integration.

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
