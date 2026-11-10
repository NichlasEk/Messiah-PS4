#ifndef MESSIAH_AUDIO_H
#define MESSIAH_AUDIO_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed RIFF PCM data; retain bytes until all voices finish. */
typedef struct {
  const uint8_t *pcm;
  uint32_t frames, rate;
  uint16_t channels, bits;
} MessiahWave;
int messiah_wave_open(MessiahWave *out, const void *data, size_t size);
/* IDX records are 128 bytes, name[120], offset and size. Validate all ranges.
 * Lookup is ASCII case-insensitive and accepts either slash. First matching
 * entry wins, as archive duplicates are legal. No path is executed/extracted.
 */
int messiah_sound_index_find(const void *index, size_t size,
                             size_t payload_size, const char *name,
                             uint32_t *offset, uint32_t *bytes);
enum { MESSIAH_AUDIO_VOICES = 32, MESSIAH_AUDIO_RATE = 48000 };
typedef struct {
  MessiahWave wave;
  uint64_t phase;
  uint32_t handle;
  float left, right;
  int loop;
} MessiahAudioVoice;
typedef struct {
  MessiahAudioVoice voices[MESSIAH_AUDIO_VOICES];
  uint32_t serial;
  uint64_t frames, nonzero_samples;
  int paused;
} MessiahAudioMixer;
/* Mixer calls require external serialization with the platform audio thread.
 * Gains are independent per channel in [0,1]. Full capacity returns zero;
 * voices are never silently stolen. Handles invalidate when playback ends. */
uint32_t messiah_audio_play(MessiahAudioMixer *, const MessiahWave *, int loop,
                            float left, float right);
int messiah_audio_stop(MessiahAudioMixer *, uint32_t handle);
/* 48kHz interleaved signed16 stereo; linear resampling, saturated sum.
 * Paused output is silent and preserves all voice cursors. */
void messiah_audio_mix(MessiahAudioMixer *, int16_t *output, size_t frames);
#endif
