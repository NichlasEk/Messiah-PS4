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
/* Original48ab1f..48ad1a variant selection, after delay/availability gates.
 * Table is count packed264-byte CMP records. class_mask is the resolved actor
 * class snapshot (including any linked-actor override); UINT32_MAX if absent.
 * percent is the already converted random draw, not a guessed RNG seed.
 * mode2 forces percent100. previous_id is root+136. Only selected index is
 * returned; caller owns RNG, delay, class lookup and root history publication.
 * -1 malformed, -2 traversal budget; output unchanged on either error. */
int messiah_sound_select(const void *records,size_t count,uint32_t id,
    uint32_t class_mask,int32_t percent,uint32_t previous_id,int32_t mode,
    size_t budget,size_t *selected);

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
int messiah_audio_playing(const MessiahAudioMixer *,uint32_t handle);
/* Changes gains without restarting the cursor; rejects stale handles. */
int messiah_audio_gain(MessiahAudioMixer *,uint32_t handle,float left,float right);
/* 48kHz interleaved signed16 stereo; linear resampling, saturated sum.
 * Paused output is silent and preserves all voice cursors. */
void messiah_audio_mix(MessiahAudioMixer *, int16_t *output, size_t frames);
#endif
