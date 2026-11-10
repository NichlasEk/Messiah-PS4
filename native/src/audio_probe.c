#include "messiah_audio.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned u32(const unsigned char *p) {
  return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 |
         (unsigned)p[3] << 24;
}
static void *load(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return NULL;
  }
  long n = ftell(f);
  if (n <= 0 || n > 256 * 1024 * 1024) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  void *p = malloc((size_t)n);
  if (!p || fread(p, 1, (size_t)n, f) != (size_t)n) {
    free(p);
    p = NULL;
  }
  fclose(f);
  *size = (size_t)n;
  return p;
}
int main(int argc, char **argv) {
  if (argc != 3)
    return 2;
  size_t ni, nd;
  unsigned char *idx = load(argv[1], &ni), *data = load(argv[2], &nd);
  if (!idx || !data || ni % 128)
    return 1;
  uint64_t frames = 0, nonzero = 0;
  unsigned count = 0;
  for (size_t at = 0; at < ni; at += 128) {
    if (!memchr(idx + at, 0, 120))
      return 1;
    unsigned off = u32(idx + at + 120), n = u32(idx + at + 124);
    MessiahWave w;
    if (off > nd || n > nd - off || messiah_wave_open(&w, data + off, n)) {
      fprintf(stderr, "wave parse failed entry%zu at%u bytes%u\n", at / 128,
              off, n);
      return 1;
    }
    MessiahAudioMixer mixer = {0};
    int16_t out[1024];
    if (!messiah_audio_play(&mixer, &w, 0, 1, 1))
      return 1;
    messiah_audio_mix(&mixer, out, 512);
    frames += w.frames;
    nonzero += mixer.nonzero_samples;
    ++count;
    /* Metadata + exact PCM byte hash for independent Python verification. */
    uint32_t hash = 2166136261u;
    size_t bytes = (size_t)w.frames * w.channels * (w.bits / 8);
    for (size_t i = 0; i < bytes; ++i)
      hash = (hash ^ w.pcm[i]) * 16777619u;
    printf("%zu %u %u %u %u %08x\n", at / 128, w.frames, w.rate, w.channels,
           w.bits, hash);
  }
  fprintf(
      stderr,
      "audio_corpus=PASS files=%u frames=%llu nonzero_output_samples=%llu\n",
      count, (unsigned long long)frames, (unsigned long long)nonzero);
  free(idx);
  free(data);
  return 0;
}
