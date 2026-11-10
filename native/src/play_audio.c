#include "play_audio.h"
#include "messiah_action_animation.h"
#include "messiah_cmp.h"
#include "play_audio_device.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum {
  AMBIENT,
  STEP0,
  STEP1,
  STEP2,
  STEP3,
  WING,
  WING2,
  WING3,
  WING4,
  LAND,
  CLIPS
};
struct PlayAudio {
  MessiahAudioMixer mixer;
  PlayAudioDevice *device;
  void *bytes[CLIPS];
  MessiahWave waves[CLIPS];
  unsigned events, jumps, resets, selections;
  uint8_t *cmp;
  size_t cmp_size, sound_count;
  MessiahCmpSpan sound_table;
  uint32_t sound_ids[CLIPS], previous[CLIPS];
  MessiahAnimationRandom random;
  int selection_error;
  float travelled;
  int grounded, airborne;
};
static int load_wave(const char *app, const char *stem, const char *name,
                     void **blob, MessiahWave *wave) {
  char path[4096];
  FILE *idx = NULL, *dta = NULL;
  void *index = NULL, *bytes = NULL;
  int result = -1;
  int n = snprintf(path, sizeof path, "%s/pc/sound/%s.idx", app, stem);
  if (n < 0 || (size_t)n >= sizeof path || !(idx = fopen(path, "rb")))
    goto done;
  if (fseek(idx, 0, SEEK_END))
    goto done;
  long length = ftell(idx);
  if (length <= 0 || length > 4 * 1024 * 1024)
    goto done;
  rewind(idx);
  index = malloc((size_t)length);
  if (!index || fread(index, 1, (size_t)length, idx) != (size_t)length)
    goto done;
  n = snprintf(path, sizeof path, "%s/pc/sound/%s.dta", app, stem);
  if (n < 0 || (size_t)n >= sizeof path || !(dta = fopen(path, "rb")) ||
      fseek(dta, 0, SEEK_END))
    goto done;
  long data_size = ftell(dta);
  uint32_t offset, size;
  if (data_size < 0 ||
      messiah_sound_index_find(index, (size_t)length, (size_t)data_size, name,
                               &offset, &size) ||
      !size || size > 32 * 1024 * 1024 || fseek(dta, (long)offset, SEEK_SET))
    goto done;
  bytes = malloc(size);
  if (!bytes || fread(bytes, 1, size, dta) != size ||
      messiah_wave_open(wave, bytes, size))
    goto done;
  *blob = bytes;
  bytes = NULL;
  result = 0;
done:
  if (idx)
    fclose(idx);
  if (dta)
    fclose(dta);
  free(index);
  free(bytes);
  return result;
}
static unsigned normalized(unsigned c) {
  if (c == '/')
    return '\\';
  return c >= 'a' && c <= 'z' ? c - 32 : c;
}
static int same_name(const char *a, const char *b) {
  while (*a && *b &&
         normalized((unsigned char)*a) == normalized((unsigned char)*b)) {
    ++a;
    ++b;
  }
  return !*a && !*b;
}
static int load_catalog(PlayAudio *a, const char *app) {
  char path[4096];
  int n = snprintf(path, sizeof path, "%s/Messiah.cmp", app);
  if (n < 0 || (size_t)n >= sizeof path)
    return -1;
  FILE *f = fopen(path, "rb");
  if (!f)
    return -1;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return -1;
  }
  long bytes = ftell(f);
  if (bytes < 44 || bytes > 256 * 1024 * 1024) {
    fclose(f);
    return -1;
  }
  rewind(f);
  a->cmp = malloc((size_t)bytes);
  a->cmp_size = (size_t)bytes;
  int fail = !a->cmp || fread(a->cmp, 1, a->cmp_size, f) != a->cmp_size;
  fclose(f);
  return fail ? -1
              : messiah_cmp_sounds(a->cmp, a->cmp_size, &a->sound_table,
                                   &a->sound_count);
}
PlayAudio *play_audio_create(const char *app) {
  static const char *names[CLIPS] = {"pc/sound/ambient/generic/city1.wav",
                                     "pc/sound/actor/footstep/footbab1.wav",
                                     "pc/sound/actor/footstep/footbab2.wav",
                                     "pc/sound/actor/footstep/footbab3.wav",
                                     "pc/sound/actor/footstep/footbab4.wav",
                                     "pc/sound/actor/bob/wing1.wav",
                                     "pc/sound/actor/bob/wing2.wav",
                                     "pc/sound/actor/bob/wing3.wav",
                                     "pc/sound/actor/bob/wing4.wav",
                                     "pc/sound/final/bob-land2.wav"};
  if (!app)
    return NULL;
  PlayAudio *a = calloc(1, sizeof *a);
  if (!a)
    return NULL;
  if (load_catalog(a, app))
    goto fail;
  /* Explicit prototype RNG snapshot, not the original boot/shared timeline. */
  a->random = (MessiahAnimationRandom){{1, 2, 3}};
  for (unsigned i = 0; i < CLIPS; ++i) {
    size_t id = 0;
    while (id < a->sound_count &&
           !same_name(names[i],
                      (const char *)a->cmp + a->sound_table.offset + id * 264))
      ++id;
    if (id == a->sound_count)
      goto fail;
    a->sound_ids[i] = (uint32_t)id;
  }
  for (unsigned i = 0; i < CLIPS; ++i)
    if (load_wave(app, i == LAND ? "espeek" : "seffx", names[i], &a->bytes[i],
                  &a->waves[i])) {
      fprintf(stderr, "audio load failed: %s\n", names[i]);
      goto fail;
    }
  if (!messiah_audio_play(&a->mixer, a->waves + AMBIENT, 1, .12f, .12f))
    goto fail;
  a->events = 1;
  if (!(a->device = play_audio_device_open(&a->mixer)))
    goto fail;
  return a;
fail:
  play_audio_destroy(a);
  return NULL;
}
void play_audio_destroy(PlayAudio *a) {
  if (!a)
    return;
  if (a->device)
    play_audio_device_close(a->device);
  printf("play audio: mixed_frames=%llu nonzero_samples=%llu events=%u "
         "selections=%u\n",
         (unsigned long long)a->mixer.frames,
         (unsigned long long)a->mixer.nonzero_samples, a->events,
         a->selections);
  for (unsigned i = 0; i < CLIPS; ++i)
    free(a->bytes[i]);
  free(a->cmp);
  free(a);
}
void play_audio_pause(PlayAudio *a, int pause) {
  if (!a)
    return;
  play_audio_device_lock(a->device);
  a->mixer.paused = !!pause;
  play_audio_device_unlock(a->device);
}
static void trigger(PlayAudio *a, unsigned clip, float volume) {
  if (clip == STEP0 || clip == WING) {
    const uint8_t *records = a->cmp + a->sound_table.offset;
    MessiahAnimationRandom next = a->random;
    int32_t percent = (int32_t)((double)messiah_animation_random_next(&next) *
                                (double)0.0030518509447574615f);
    size_t selected;
    if (messiah_sound_select(records, a->sound_count, a->sound_ids[clip],
                             UINT32_MAX, percent, a->previous[clip], 0,
                             a->sound_count * 2, &selected)) {
      a->selection_error = -1;
      return;
    }
    unsigned loaded = 0;
    while (loaded < CLIPS &&
           strcmp((const char *)records + selected * 264,
                  (const char *)records + a->sound_ids[loaded] * 264))
      ++loaded;
    if (loaded == CLIPS) {
      a->selection_error = -1;
      return;
    }
    a->random = next;
    a->previous[clip] = (uint32_t)selected;
    ++a->selections;
    clip = loaded;
  }
  if (messiah_audio_play(&a->mixer, a->waves + clip, 0, volume, volume))
    ++a->events;
}
void play_audio_tick(PlayAudio *a, float travel, int grounded, unsigned jumps,
                     unsigned resets) {
  if (!a)
    return;
  play_audio_device_lock(a->device);
  if (resets != a->resets) {
    a->airborne = 0;
    a->travelled = 0;
  } else {
    if (jumps != a->jumps) {
      trigger(a, WING, .65f);
      a->airborne = 1;
    }
    if (grounded && !a->grounded && a->airborne) {
      trigger(a, LAND, .5f);
      a->airborne = 0;
    }
    if (grounded && isfinite(travel) && travel > 0) {
      a->travelled += fminf(travel, 70);
      if (a->travelled >= 70) {
        a->travelled -= 70;
        trigger(a, STEP0, .65f);
      }
    } else
      a->travelled = 0;
  }
  a->grounded = grounded;
  a->jumps = jumps;
  a->resets = resets;
  play_audio_device_unlock(a->device);
}
void play_audio_stats(PlayAudio *a, uint64_t *frames, uint64_t *nonzero,
                      unsigned *events, int *error) {
  play_audio_device_lock(a->device);
  *frames = a->mixer.frames;
  *nonzero = a->mixer.nonzero_samples;
  *events = a->events;
  *error = a->selection_error ? a->selection_error
                              : play_audio_device_error(a->device);
  play_audio_device_unlock(a->device);
}
