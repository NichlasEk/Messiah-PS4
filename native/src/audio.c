#include "messiah_audio.h"
#include <math.h>
#include <string.h>
static uint32_t u32(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}
static unsigned u16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
int messiah_wave_open(MessiahWave *out, const void *bytes, size_t size) {
  const uint8_t *p = bytes;
  if (!out || !p || size < 12 || memcmp(p, "RIFF", 4) ||
      memcmp(p + 8, "WAVE", 4) || u32(p + 4) != size - 8)
    return -1;
  MessiahWave w = {0};
  int format = 0, data = 0;
  size_t at = 12;
  while (at < size) {
    if (size - at < 8)
      return -1;
    uint32_t n = u32(p + at + 4);
    const uint8_t *chunk = p + at;
    at += 8;
    if (n > size - at)
      return -1;
    if (!memcmp(chunk, "fmt ", 4)) {
      if (format++ || n < 16 || u16(p + at) != 1)
        return -1;
      w.channels = (uint16_t)u16(p + at + 2);
      w.rate = u32(p + at + 4);
      w.bits = (uint16_t)u16(p + at + 14);
      if ((w.channels != 1 && w.channels != 2) ||
          (w.bits != 8 && w.bits != 16) || w.rate < 1000 || w.rate > 192000)
        return -1;
      unsigned align = w.channels * (w.bits / 8);
      if (u16(p + at + 12) != align || u32(p + at + 8) != w.rate * align)
        return -1;
    } else if (!memcmp(chunk, "data", 4)) {
      if (data++ || !n)
        return -1;
      w.pcm = p + at;
      w.frames = n; /* bytes until fmt has been seen */
    }
    at += n;
    if (n & 1) {
      if (at == size)
        return -1;
      ++at;
    }
  }
  if (!format || !data)
    return -1;
  unsigned stride = w.channels * (w.bits / 8);
  if (w.frames % stride)
    return -1;
  w.frames /= stride;
  *out = w;
  return 0;
}
static unsigned fold(unsigned c) {
  if (c == '/')
    return '\\';
  return c >= 'a' && c <= 'z' ? c - 32 : c;
}
int messiah_sound_index_find(const void *index, size_t size, size_t payload,
                             const char *name, uint32_t *offset,
                             uint32_t *bytes) {
  if (!index || !size || size % 128 || !name || !offset || !bytes)
    return -1;
  const uint8_t *p = index;
  uint32_t found_offset = 0, found_size = 0;
  int found = 0;
  for (size_t at = 0; at < size; at += 128) {
    const uint8_t *end = memchr(p + at, 0, 120);
    if (!end || end == p + at)
      return -1;
    uint32_t off = u32(p + at + 120), n = u32(p + at + 124);
    if (off > payload || n > payload - off)
      return -1;
    size_t k = 0;
    while (p[at + k] && name[k] &&
           fold(p[at + k]) == fold((unsigned char)name[k]))
      ++k;
    if (!found && !p[at + k] && !name[k]) {
      found_offset = off;
      found_size = n;
      found = 1;
    }
  }
  if (!found)
    return -1;
  *offset = found_offset;
  *bytes = found_size;
  return 0;
}
uint32_t messiah_audio_play(MessiahAudioMixer *m, const MessiahWave *w,
                            int loop, float left, float right) {
  if (!m || !w || !w->pcm || !w->frames || w->rate < 1000 || w->rate > 192000 ||
      (w->bits != 8 && w->bits != 16) ||
      (w->channels != 1 && w->channels != 2) || !isfinite(left) ||
      !isfinite(right) || left < 0 || left > 1 || right < 0 || right > 1)
    return 0;
  for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i)
    if (!m->voices[i].handle) {
      /* A serial wraps only after 2^32 requests. Avoid live-handle collisions.
       */
      int collision;
      do {
        if (!++m->serial)
          ++m->serial;
        collision = 0;
        for (unsigned j = 0; j < MESSIAH_AUDIO_VOICES; ++j)
          collision |= m->voices[j].handle == m->serial;
      } while (collision);
      m->voices[i] = (MessiahAudioVoice){*w, 0, m->serial, left, right, !!loop};
      return m->serial;
    }
  return 0;
}
int messiah_audio_stop(MessiahAudioMixer *m, uint32_t handle) {
  if (m && handle)
    for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i)
      if (m->voices[i].handle == handle) {
        m->voices[i].handle = 0;
        return 0;
      }
  return -1;
}
int messiah_audio_playing(const MessiahAudioMixer *m, uint32_t handle) {
  if (m && handle)
    for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i)
      if (m->voices[i].handle == handle)
        return 1;
  return 0;
}
int messiah_audio_gain(MessiahAudioMixer *m, uint32_t handle, float left,
                       float right) {
  if (!m || !handle || !isfinite(left) || !isfinite(right) || left < 0 ||
      left > 1 || right < 0 || right > 1)
    return -1;
  for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i)
    if (m->voices[i].handle == handle) {
      m->voices[i].left = left;
      m->voices[i].right = right;
      return 0;
    }
  return -1;
}
static double sample(const MessiahWave *w, uint32_t frame, unsigned channel) {
  size_t at = ((size_t)frame * w->channels + (w->channels == 1 ? 0 : channel)) *
              (w->bits / 8);
  if (w->bits == 8)
    return ((int)w->pcm[at] - 128) * 256;
  unsigned raw = u16(w->pcm + at);
  return raw < 32768 ? (double)raw : (double)((int)raw - 65536);
}
void messiah_audio_mix(MessiahAudioMixer *m, int16_t *out, size_t frames) {
  for (size_t frame = 0; frame < frames; ++frame) {
    double sum[2] = {0, 0};
    if (!m->paused)
      for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i) {
        MessiahAudioVoice *v = m->voices + i;
        if (!v->handle)
          continue;
        uint64_t end = (uint64_t)v->wave.frames * MESSIAH_AUDIO_RATE;
        if (v->phase >= end) {
          if (v->loop)
            v->phase %= end;
          else {
            v->handle = 0;
            continue;
          }
        }
        uint32_t a = (uint32_t)(v->phase / MESSIAH_AUDIO_RATE), b = a + 1;
        if (b == v->wave.frames)
          b = v->loop ? 0 : a;
        double f = (double)(v->phase % MESSIAH_AUDIO_RATE) / MESSIAH_AUDIO_RATE;
        for (unsigned k = 0; k < 2; ++k) {
          double x = sample(&v->wave, a, k), y = sample(&v->wave, b, k);
          sum[k] += (x + (y - x) * f) * (k ? v->right : v->left);
        }
        v->phase += v->wave.rate;
        if (!v->loop && v->phase >= end)
          v->handle = 0;
      }
    for (unsigned k = 0; k < 2; ++k) {
      double value = fmax(-32768, fmin(32767, sum[k]));
      out[frame * 2 + k] = (int16_t)value;
      m->nonzero_samples += out[frame * 2 + k] != 0;
    }
    ++m->frames;
  }
}
