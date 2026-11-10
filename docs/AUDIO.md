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

The prototype reads only seven selected WAVs by seeking in seffx/espeek DTA
archives. No extraction or conversion is needed, and the archives are not
loaded wholesale. SDL uses an audio callback/device lock. The PS4 backend uses
a dedicated ScePthread, mutex and 512-frame SceAudioOut submissions, with checked
startup/output and explicit shutdown/join before freeing sample storage.

Current prototype events:

- Quiet looping City1 ambience.
- Four Bob footstep variants, selected in sequence every 70 grounded travel units.
- Wing sample on a successful jump.
- Bob landing reaction when grounded after that jump.
- Pause produces silence and retains playback cursors.

These are explicit prototype mappings from original filenames, not recovered
sample IDs, action keyframes or script scheduling. Material-specific footsteps,
random selection/pitch, spatial attenuation, reverb, VM Sample/Stop/Volume/Playing
services, sound ownership by actors/scenes and Ogg music remain to implement.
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
`b0d5002f9d5fb1023f0333c16f95b8c94b054d3a9061668486ec3fff5a6e1b1f`.
Original WAVs, recordings, binaries and generated reports remain local/ignored.
No PKG or physical-console audio result exists yet.
