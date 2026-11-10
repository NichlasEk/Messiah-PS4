#include "messiah_audio.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
static void put32(uint8_t *p, uint32_t v) {
  for (unsigned i = 0; i < 4; ++i)
    p[i] = (uint8_t)(v >> (8 * i));
}
static uint8_t wav[48] = {'R', 'I', 'F', 'F', 40,   0,    0,   0,   'W', 'A',
                          'V', 'E', 'f', 'm', 't',  ' ',  16,  0,   0,   0,
                          1,   0,   1,   0,   0x80, 0xbb, 0,   0,   0,   0x77,
                          1,   0,   2,   0,   16,   0,    'd', 'a', 't', 'a',
                          4,   0,   0,   0,   0,    0x40, 0,   0xc0};
int main(void) {
  MessiahWave w = {0};
  assert(!messiah_wave_open(&w, wav, sizeof wav));
  assert(w.frames == 2 && w.rate == 48000 && w.channels == 1 && w.bits == 16);
  MessiahWave sentinel = w;
  assert(messiah_wave_open(&w, wav, sizeof wav - 1));
  assert(!memcmp(&w, &sentinel, sizeof w));
  uint8_t bad[48];
  memcpy(bad, wav, 48);
  bad[34] = 24;
  assert(messiah_wave_open(&w, bad, 48));
  memcpy(bad, wav, 48);
  put32(bad + 40, 0xffffffff);
  assert(messiah_wave_open(&w, bad, 48));
  uint8_t idx[256] = {0};
  memcpy(idx, "PC\\SOUND\\TEST.WAV", 18);
  put32(idx + 124, 48);
  memcpy(idx + 128, idx, 128);
  uint32_t off = 7, len = 8;
  assert(!messiah_sound_index_find(idx, 256, 48, "pc/sound/test.wav", &off,
                                   &len) &&
         off == 0 && len == 48);
  put32(idx + 248, 49);
  assert(
      messiah_sound_index_find(idx, 256, 48, "pc/sound/test.wav", &off, &len));
  assert(len == 48);
  MessiahAudioMixer m = {0};
  int16_t out[32];
  uint32_t h = messiah_audio_play(&m, &w, 0, 1, .5f);
  assert(h);
  messiah_audio_mix(&m, out, 3);
  assert(out[0] == 16384 && out[1] == 8192 && out[2] == -16384 &&
         out[3] == -8192 && out[4] == 0);
  assert(messiah_audio_stop(&m, h));
  w.rate = 24000;
  assert(messiah_audio_play(&m, &w, 1, 1, 1));
  messiah_audio_mix(&m, out, 4);
  assert(out[0] == 16384 && out[2] == 0 && out[4] == -16384 && out[6] == 0);
  uint64_t phase = m.voices[0].phase;
  m.paused = 1;
  messiah_audio_mix(&m, out, 3);
  assert(!out[0] && !out[5] && m.voices[0].phase == phase);
  m.paused = 0;
  uint8_t pcm8[] = {0, 255};
  MessiahWave b = {pcm8, 1, 48000, 2, 8};
  memset(&m, 0, sizeof m);
  assert(messiah_audio_play(&m, &b, 1, 1, 1));
  messiah_audio_mix(&m, out, 1);
  assert(out[0] == -32768 && out[1] == 32512);
  memset(&m, 0, sizeof m);
  w.rate = 48000;
  for (unsigned i = 0; i < MESSIAH_AUDIO_VOICES; ++i)
    assert(messiah_audio_play(&m, &w, 1, 1, 1));
  assert(!messiah_audio_play(&m, &w, 0, 1, 1));
  messiah_audio_mix(&m, out, 2);
  assert(out[0] == 32767 && out[2] == -32768);
  assert(!messiah_audio_play(&m, &w, 0, NAN, 1));
  uint8_t table[264 * 4] = {0};
  for (unsigned i = 0; i < 4; ++i) {
    put32(table + i * 264 + 140, i);
    put32(table + i * 264 + 212, UINT32_MAX);
  }
  table[125] = 25;
  put32(table + 208, 2);
  table[2 * 264 + 125] = 50;
  table[3 * 264 + 125] = 100;
  size_t selected = 99;
  assert(!messiah_sound_select(table, 4, 0, UINT32_MAX, 60, UINT32_MAX, 0, 10,
                               &selected) &&
         selected == 3);
  assert(
      !messiah_sound_select(table, 4, 0, UINT32_MAX, 60, 3, 0, 10, &selected) &&
      selected == 2);
  assert(
      !messiah_sound_select(table, 4, 0, UINT32_MAX, 20, 0, 0, 10, &selected) &&
      selected == 2);
  table[122] = 1;
  assert(
      !messiah_sound_select(table, 4, 0, UINT32_MAX, 20, 0, 0, 10, &selected) &&
      selected == 0);
  table[122] = 0;
  assert(
      !messiah_sound_select(table, 4, 0, UINT32_MAX, 20, 3, 2, 10, &selected) &&
      selected == 3);
  put32(table + 212, 0x2000);
  assert(!messiah_sound_select(table, 4, 0, 0x6000, 20, UINT32_MAX, 0, 10,
                               &selected) &&
         selected == 2);
  put32(table + 208, 99);
  selected = 77;
  assert(messiah_sound_select(table, 4, 0, 0x6000, 20, 0, 0, 10, &selected) ==
             -1 &&
         selected == 77);
  put32(table + 208, 0);
  assert(messiah_sound_select(table, 4, 0, 0x6000, 20, 0, 0, 1, &selected) ==
             -2 &&
         selected == 77);
  puts("native audio PCM parsing/resample/loop/pause/saturation/capacity PASS");
  return 0;
}
