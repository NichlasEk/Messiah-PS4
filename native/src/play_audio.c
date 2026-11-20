#include "play_audio.h"
#include "messiah_cmp.h"
#include "messiah_sound.h"
#include "messiah_world_actor.h"
#include "play_audio_device.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { CACHE_SLOTS = 64, CACHE_BYTES = 64 * 1024 * 1024 };
/* Prototype roots are separate constants, not cache/voice indices. */
static const char *prototype_names[4] = {"pc/sound/ambient/generic/city1.wav",
                                         "pc/sound/actor/footstep/footbab1.wav",
                                         "pc/sound/actor/bob/wing1.wav",
                                         "pc/sound/final/bob-land2.wav"};
typedef struct {
  uint8_t *bytes;
  size_t size;
  MessiahWave wave;
  unsigned refs;
  uint64_t age;
  char name[120];
} CachedWave;
typedef struct SpeechOwner {
  uint64_t owner;
  MessiahSoundSpeech state;
  struct SpeechOwner *next;
} SpeechOwner;
struct PlayAudio {
  PlaySampleTrace *sample_trace;
  SpeechOwner *speech;
  size_t speech_count;
  MessiahWorldActors *world;
  MessiahAudioMixer mixer;
  PlayAudioDevice *device;
  uint8_t *cmp;
  size_t cmp_size, count;
  MessiahCmpSpan table;
  char *app;
  CachedWave cache[CACHE_SLOTS];
  size_t cache_bytes;
  uint64_t age;
  MessiahSoundInstance instances[MESSIAH_AUDIO_VOICES];
  uint32_t handles[MESSIAH_AUDIO_VOICES];
  uint16_t durations[MESSIAH_AUDIO_VOICES];
  unsigned resources[MESSIAH_AUDIO_VOICES];
  uint64_t sources[MESSIAH_AUDIO_VOICES];
  size_t voices;
  uint32_t *previous;
  uint16_t *delays;
  MessiahAnimationRandom random;
  uint32_t prototype_ids[4], prototype_flags;
  unsigned events, selections, script_calls, jumps, resets;
  int error;
  float travelled;
  int grounded, airborne;
};
static int speech_state(PlayAudio *a, uint64_t owner, int create,
                         MessiahSoundSpeech **out) {
  *out = NULL;
  if (!owner) return 0;
  if (a->world) {
    MessiahWorldActor *actor = messiah_world_actor_get(a->world, owner);
    if (!actor) return -1;
    *out = &actor->speech;
    return 0;
  }
  SpeechOwner *speech = a->speech;
  while (speech && speech->owner != owner) speech = speech->next;
  if (!speech && create) {
    if (a->speech_count >= 4096 || !(speech = calloc(1, sizeof *speech)))
      return -2;
    speech->owner = owner; speech->next = a->speech;
    a->speech = speech; ++a->speech_count;
  }
  if (speech) *out = &speech->state;
  return 0;
}
static uint32_t u32(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}
static unsigned u16(const uint8_t *p) { return p[0] | (unsigned)p[1] << 8; }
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
static uint8_t *read_blob(const char *path, size_t limit, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return NULL;
  }
  long n = ftell(f);
  if (n <= 0 || (size_t)n > limit) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  uint8_t *bytes = malloc((size_t)n);
  if (!bytes || fread(bytes, 1, (size_t)n, f) != (size_t)n) {
    free(bytes);
    bytes = NULL;
  }
  fclose(f);
  if (bytes)
    *size = (size_t)n;
  return bytes;
}
static int load_wave(const char *app, const char *stem, const char *name,
                     uint8_t **blob, size_t *bytes, MessiahWave *wave) {
  char path[4096];
  size_t index_size = 0;
  uint8_t *index = NULL, *pcm = NULL;
  FILE *f = NULL;
  int result = -1;
  int n = snprintf(path, sizeof path, "%s/pc/sound/%s.idx", app, stem);
  if (n < 0 || (size_t)n >= sizeof path ||
      !(index = read_blob(path, 4 * 1024 * 1024, &index_size)))
    goto done;
  n = snprintf(path, sizeof path, "%s/pc/sound/%s.dta", app, stem);
  if (n < 0 || (size_t)n >= sizeof path || !(f = fopen(path, "rb")) ||
      fseek(f, 0, SEEK_END))
    goto done;
  long total = ftell(f);
  uint32_t offset, size;
  if (total < 0 ||
      messiah_sound_index_find(index, index_size, (size_t)total, name, &offset,
                               &size) ||
      !size || size > CACHE_BYTES || fseek(f, (long)offset, SEEK_SET))
    goto done;
  pcm = malloc(size);
  if (!pcm || fread(pcm, 1, size, f) != size ||
      messiah_wave_open(wave, pcm, size))
    goto done;
  *blob = pcm;
  *bytes = size;
  pcm = NULL;
  result = 0;
done:
  if (f)
    fclose(f);
  free(index);
  free(pcm);
  return result;
}
static int cache_wave(PlayAudio *a, const char *name, unsigned *slot) {
  for (unsigned i = 0; i < CACHE_SLOTS; ++i)
    if (a->cache[i].bytes && same_name(name, a->cache[i].name)) {
      a->cache[i].age = ++a->age;
      *slot = i;
      return 0;
    }
  uint8_t *bytes = NULL;
  size_t size = 0;
  MessiahWave wave;
  if (load_wave(a->app, "seffx", name, &bytes, &size, &wave) &&
      load_wave(a->app, "espeek", name, &bytes, &size, &wave))
    return -1;
  for (;;) {
    size_t empty = SIZE_MAX, oldest = SIZE_MAX;
    for (unsigned i = 0; i < CACHE_SLOTS; ++i) {
      if (!a->cache[i].bytes) {
        empty = i;
        break;
      }
      if (!a->cache[i].refs &&
          (oldest == SIZE_MAX || a->cache[i].age < a->cache[oldest].age))
        oldest = i;
    }
    if (empty != SIZE_MAX && size <= CACHE_BYTES - a->cache_bytes) {
      CachedWave *c = a->cache + empty;
      *c = (CachedWave){
          .bytes = bytes, .size = size, .wave = wave, .age = ++a->age};
      size_t length = strlen(name);
      if (length >= sizeof c->name) {
        free(bytes);
        memset(c, 0, sizeof *c);
        return -1;
      }
      memcpy(c->name, name, length + 1);
      a->cache_bytes += size;
      *slot = (unsigned)empty;
      return 0;
    }
    if (oldest == SIZE_MAX) {
      /* An empty slot can precede an evictable entry during a byte-budget pass.
       */
      for (unsigned i = 0; i < CACHE_SLOTS; ++i)
        if (a->cache[i].bytes && !a->cache[i].refs &&
            (oldest == SIZE_MAX || a->cache[i].age < a->cache[oldest].age))
          oldest = i;
    }
    if (oldest == SIZE_MAX) {
      free(bytes);
      return -2;
    }
    CachedWave *c = a->cache + oldest;
    a->cache_bytes -= c->size;
    free(c->bytes);
    memset(c, 0, sizeof *c);
  }
}
static int position_of(PlayAudioScriptContext *c, const MessiahScriptSound *r,
                       float out[3]) {
  if (r->position_valid)
    memcpy(out, r->position, 12);
  else if (r->actor_position) {
    if (!(r->owner ? r->owner : c->owner))
      return -1;
    memcpy(out, c->actor_position, 12);
  } else if (!c->position ||
             c->position(c->position_context, r->position_bits, out))
    return -1;
  for (unsigned k = 0; k < 3; ++k)
    if (!isfinite(out[k]))
      return -1;
  return 0;
}
static void erase_voice(PlayAudio *a, size_t index) {
  --a->cache[a->resources[index]].refs;
  size_t rest = --a->voices - index;
  memmove(a->instances + index, a->instances + index + 1,
          rest * sizeof a->instances[0]);
  memmove(a->handles + index, a->handles + index + 1,
          rest * sizeof a->handles[0]);
  memmove(a->durations + index, a->durations + index + 1,
          rest * sizeof a->durations[0]);
  memmove(a->resources + index, a->resources + index + 1,
          rest * sizeof a->resources[0]);
  memmove(a->sources + index, a->sources + index + 1,
          rest * sizeof a->sources[0]);
}
void play_audio_update(PlayAudio *a, unsigned ticks) {
  if (!a)
    return;
  play_audio_device_lock(a->device);
  for (size_t i = 0; i < a->voices;) {
    if (!messiah_audio_playing(&a->mixer, a->handles[i]))
      erase_voice(a, i);
    else {
      if (messiah_sound_duration(&a->durations[i], &a->instances[i].loop,
                                 &a->instances[i].stopping, ticks) == 1 &&
          a->instances[i].spatial == 1)
        messiah_audio_stop(&a->mixer, a->handles[i]);
      ++i;
    }
  }
  for (size_t i = 0; i < a->count; ++i)
    if (a->delays[i] && a->delays[i] < 32768)
      a->delays[i] =
          ticks >= a->delays[i] ? 0 : (uint16_t)(a->delays[i] - ticks);
  play_audio_device_unlock(a->device);
  for (SpeechOwner *s = a->speech; s; s = s->next)
    messiah_sound_speech_tick(&s->state, ticks);
}
void play_audio_actor_removed(PlayAudio *a, uint64_t owner) {
  if (!a || !owner)
    return;
  play_audio_device_lock(a->device);
  for (size_t i = 0; i < a->voices;) {
    if (a->sources[i] == owner) {
      messiah_audio_stop(&a->mixer, a->handles[i]);
      erase_voice(a, i);
    } else
      ++i;
  }
  play_audio_device_unlock(a->device);
  SpeechOwner **link = &a->speech;
  while (*link) {
    SpeechOwner *s = *link;
    if (s->owner == owner) {
      *link = s->next; free(s); --a->speech_count; break;
    }
    link = &s->next;
  }
}
static void world_audio_removed(void *context, uint64_t owner) {
  PlayAudio *a = context;
  if (owner)
    play_audio_actor_removed(a, owner);
  else
    a->world = NULL;
}
int play_audio_attach_world(PlayAudio *a, MessiahWorldActors *world) {
  if (!a || !world || a->prototype_flags || a->speech ||
      (a->world && a->world != world))
    return -1;
  if (messiah_world_audio_sink(world, a, world_audio_removed))
    return -1;
  a->world = world;
  return 0;
}
void play_audio_detach_world(PlayAudio *a) {
  if (!a || !a->world)
    return;
  MessiahWorldActors *world = a->world;
  for (size_t i = 0; i < a->voices;) {
    uint64_t source = a->sources[i];
    if (source && messiah_world_actor_get(world, source))
      play_audio_actor_removed(a, source);
    else
      ++i;
  }
  messiah_world_audio_sink(world, a, NULL);
  a->world = NULL;
}
void play_audio_actor_moved(PlayAudio *a, uint64_t owner,
                            const float position[3]) {
  if (!a || !owner || !position)
    return;
  for (unsigned k = 0; k < 3; ++k)
    if (!isfinite(position[k]))
      return;
  play_audio_device_lock(a->device);
  for (size_t i = 0; i < a->voices; ++i)
    if (a->instances[i].spatial == 1 && a->instances[i].owner == owner)
      memcpy(a->instances[i].position, position, 12);
  play_audio_device_unlock(a->device);
}
void play_audio_trace_sample(PlayAudio *a,PlaySampleTrace *trace) {
  if (a) a->sample_trace=trace;
}
int play_audio_script(void *opaque, const MessiahScriptSound *r) {
  PlayAudioScriptContext *c = opaque;
  if (!c || !c->audio || !r)
    return -1;
  PlayAudio *a = c->audio;
  if (!r->enabled)
    return 0;
  uint64_t owner = r->owner ? r->owner : c->owner;
  if (r->type == 44 || r->type == 57) {
    float p[3];
    const float *point = NULL;
    if (r->type == 44 && !r->actor_position) {
      if (position_of(c, r, p))
        return -1;
      point = p;
    }
    size_t selected;
    uint8_t stop;
    play_audio_device_lock(a->device);
    int rc =
        messiah_sound_control(a->instances, a->voices, r->type, r->id, owner, 0,
                              point, r->volume, &selected, &stop);
    if (!rc && selected != SIZE_MAX) {
      if (stop)
        messiah_audio_stop(&a->mixer, a->handles[selected]);
      else if (r->type == 57 &&
               messiah_audio_playing(&a->mixer, a->handles[selected])) {
        float gain =
            (float)pow(10.0, a->instances[selected].centibels / 2000.0);
        rc = messiah_audio_gain(&a->mixer, a->handles[selected], gain, gain);
      }
    }
    if (!rc)
      ++a->script_calls;
    play_audio_device_unlock(a->device);
    return rc;
  }
  if (r->type != 5 || r->id >= a->count)
    return -1;
  PlaySampleTrace *trace=a->sample_trace;
  if (trace && trace->sample==r->id) ++trace->requests;
  const uint8_t *table = a->cmp + a->table.offset,
                *root = table + (size_t)r->id * 264;
  if (!root[0])
    return -1;
  if (root[200] == 2 || (c->mode == 2 && root[126]))
    return 0;
  MessiahSoundSpeech *speech;
  int speech_result = speech_state(a, owner, root[123], &speech);
  if (speech_result) return speech_result;
  messiah_sound_speech_override(speech,
      root[123], a->previous[r->id], &a->delays[r->id]);
  /* Resource identity is the selected sound ID, not owner or cache filename.
   * Retired buffers leave this snapshot only at the explicit cleanup stage. */
  play_audio_device_lock(a->device);
  int present = messiah_sound_resource_present(a->instances, a->voices, r->id);
  int admitted = messiah_sound_admit(&a->delays[r->id],
                                     (uint16_t)u16(root + 216), present, 0);
  play_audio_device_unlock(a->device);
  if (admitted <= 0)
    return admitted;
  float p[3];
  if (position_of(c, r, p))
    return -1;
  size_t selected = r->id;
  MessiahAnimationRandom next;
  int consumes = root[125] != 200;
  if (consumes) {
    if (!c->random)
      return -1;
    next = *c->random;
    int32_t percent = (int32_t)((double)messiah_animation_random_next(&next) *
                                (double)0.0030518509447574615f);
    if (messiah_sound_select(table, a->count, r->id, c->class_mask, percent,
                             a->previous[r->id], c->mode, a->count * 2,
                             &selected))
      return -1;
  }
  const uint8_t *definition = table + selected * 264;
  if (owner && definition[123] && !speech) {
    speech_result = speech_state(a, owner, 1, &speech);
    if (speech_result) return speech_result;
  }
  a->previous[r->id] = u32(definition + 140);
  if (consumes) { *c->random = next; ++a->selections; }
  /* Original speech replacement/state writes occur even if loading fails. */
  uint16_t previous_speech = messiah_sound_speech_commit(
      speech, definition[123],
      u32(definition + 140), (uint16_t)u16(definition + 216));
  if (previous_speech) {
    size_t matched; uint8_t stop;
    play_audio_device_lock(a->device);
    int rc = messiah_sound_control(a->instances, a->voices, 44,
        previous_speech, owner, 0, NULL, 0, &matched, &stop);
    if (!rc && stop) messiah_audio_stop(&a->mixer, a->handles[matched]);
    play_audio_device_unlock(a->device);
    if (rc) return rc;
  }
  unsigned resource;
  if (cache_wave(a, (const char *)definition, &resource))
    return -1;
  play_audio_device_lock(a->device);
  if (a->voices >= MESSIAH_AUDIO_VOICES) {
    play_audio_device_unlock(a->device);
    return -2;
  }
  int16_t db = messiah_sound_centibels(r->volume);
  float gain = (float)pow(10.0, db / 2000.0);
  uint32_t handle = messiah_audio_play(&a->mixer, &a->cache[resource].wave,
                                       definition[196] != 0, gain, gain);
  if (!handle) {
    play_audio_device_unlock(a->device);
    return -2;
  }
  memmove(a->instances + 1, a->instances, a->voices * sizeof a->instances[0]);
  memmove(a->handles + 1, a->handles, a->voices * sizeof a->handles[0]);
  memmove(a->durations + 1, a->durations, a->voices * sizeof a->durations[0]);
  memmove(a->resources + 1, a->resources, a->voices * sizeof a->resources[0]);
  memmove(a->sources + 1, a->sources, a->voices * sizeof a->sources[0]);
  a->instances[0] =
      (MessiahSoundInstance){.id = u32(definition + 140),
                             .owner = r->actor_position ? owner : 0,
                             .centibels = db,
                             .loop = definition[196],
                             .spatial = definition[197],
                             .started = 1};
  memcpy(a->instances[0].position, p, 12);
  a->handles[0] = handle;
  a->durations[0] = (uint16_t)r->parameter;
  a->resources[0] = resource;
  a->sources[0] = owner;
  ++a->voices;
  ++a->cache[resource].refs;
  if (handle && trace && trace->sample==r->id) ++trace->starts;
  ++a->events;
  ++a->script_calls;
  play_audio_device_unlock(a->device);
  return 0;
}
int play_audio_script_playing(void *opaque, const MessiahScriptSound *r,
                              int *playing) {
  PlayAudioScriptContext *c = opaque;
  if (!c || !c->audio || !r || r->type != 77 || !playing)
    return -1;
  if (!r->enabled) {
    *playing = 0;
    return 0;
  }
  float p[3];
  const float *point = NULL;
  if (!r->actor_position) {
    if (position_of(c, r, p))
      return -1;
    point = p;
  }
  PlayAudio *a = c->audio;
  uint64_t owner = r->owner ? r->owner : c->owner;
  size_t selected;
  uint8_t stop;
  play_audio_device_lock(a->device);
  int rc = messiah_sound_control(a->instances, a->voices, 77, r->id, owner, 0,
                                 point, 0, &selected, &stop);
  if (!rc) {
    *playing = selected != SIZE_MAX;
    ++a->script_calls;
  }
  play_audio_device_unlock(a->device);
  return rc;
}
static int origin_position(void *context, uint32_t token, float output[3]) {
  if (token)
    return -1;
  memcpy(output, context, 12);
  return 0;
}
static int wait_direction(void *context, uint16_t mode, uint32_t mask) {
  uint32_t *flags = context;
  if (!flags)
    return -1;
  if (mode == 38)
    *flags &= ~mask;
  else if (mode == 36)
    *flags |= mask;
  else
    return -1;
  return 0;
}
/* A real VM command, with synthetic event timing supplied by the prototype. */
static int vm_event(PlayAudioScriptContext *c, unsigned type, uint32_t id,
                    int16_t volume, uint32_t *wait_flags) {
  uint8_t command[32] = {0}, op[32] = {0};
  command[3] = 255;
  command[16] = 1;
  op[0] = (uint8_t)type;
  for (unsigned k = 0; k < 4; ++k)
    op[4 + k] = (uint8_t)(id >> (k * 8));
  unsigned at = type == 57 ? 8 : 10;
  op[at] = (uint8_t)volume;
  op[at + 1] = (uint8_t)((uint16_t)volume >> 8);
  if (type != 57 && c->owner)
    op[8] = op[9] = 255;
  MessiahCommandLinks links = {SIZE_MAX, SIZE_MAX, SIZE_MAX};
  MessiahCmpCommand desc = {{0, 32}, 0, 1};
  MessiahCmpSpan span = {0, 32};
  MessiahCmpProgram program = {command, &links, &desc, &span,  1,
                               1,       1,      1,     {0, 32}};
  uint8_t origin[8] = {0};
  origin[2] = 2;
  MessiahMutableScalarScope scope = {.locals = origin, .local_count = 1};
  MessiahScriptCalls calls = {.context = wait_flags,
                              .sound_context = c,
                              .direction = wait_flags ? wait_direction : NULL,
                              .max_call_depth = 1,
                              .sound_available = 1,
                              .sound = play_audio_script,
                              .sound_playing = play_audio_script_playing};
  MessiahScalarRun report;
  size_t budget = 10;
  int status = messiah_run_script_calls(op, 32, &program, &scope, NULL, &calls,
                                        &budget, &report);
  return status ? status : (report.operations == 1 ? 0 : -1);
}
PlayAudio *play_audio_create_ex(const char *app, unsigned flags) {
  if (!app || (flags & ~PLAY_AUDIO_PROTOTYPE))
    return NULL;
  PlayAudio *a = calloc(1, sizeof *a);
  if (!a)
    return NULL;
  a->app = malloc(strlen(app) + 1);
  if (!a->app)
    goto fail;
  strcpy(a->app, app);
  char path[4096];
  int n = snprintf(path, sizeof path, "%s/Messiah.cmp", app);
  if (n < 0 || (size_t)n >= sizeof path ||
      !(a->cmp = read_blob(path, 256 * 1024 * 1024, &a->cmp_size)) ||
      messiah_cmp_sounds(a->cmp, a->cmp_size, &a->table, &a->count))
    goto fail;
  a->previous = calloc(a->count ? a->count : 1, sizeof *a->previous);
  a->delays = calloc(a->count ? a->count : 1, sizeof *a->delays);
  if (!a->previous || !a->delays)
    goto fail;
  for (size_t i = 0; i < a->count; ++i) {
    const uint8_t *r = a->cmp + a->table.offset + i * 264;
    /* Original loaded sound IDs are table ordinals. Preserve that unique
     * resource identity even when multiple descriptors share one WAV. */
    if (r[0] && u32(r + 140) != i)
      goto fail;
    a->previous[i] = u32(r + 136);
    a->delays[i] = (uint16_t)u16(r + 218);
  }
  a->random = (MessiahAnimationRandom){{1, 2, 3}};
  a->prototype_flags = flags;
  if (!(a->device = play_audio_device_open(&a->mixer)))
    goto fail;
  if (flags & PLAY_AUDIO_PROTOTYPE) {
    for (unsigned i = 0; i < 4; ++i) {
      size_t id = 0;
      while (id < a->count &&
             !same_name(prototype_names[i],
                        (const char *)a->cmp + a->table.offset + id * 264))
        ++id;
      if (id == a->count)
        goto fail;
      a->prototype_ids[i] = (uint32_t)id;
    }
    PlayAudioScriptContext c = {
        .audio = a, .owner = 0, .class_mask = UINT32_MAX, .random = &a->random};
    c.position = origin_position;
    c.position_context = c.actor_position;
    if (vm_event(&c, 5, a->prototype_ids[0], 54, NULL))
      goto fail;
  }
  return a;
fail:
  play_audio_destroy(a);
  return NULL;
}
PlayAudio *play_audio_create(const char *app) {
  return play_audio_create_ex(app, PLAY_AUDIO_PROTOTYPE);
}
void play_audio_destroy(PlayAudio *a) {
  if (!a)
    return;
  play_audio_detach_world(a);
  if (a->device)
    play_audio_device_close(a->device);
  while (a->speech) {
    SpeechOwner *s = a->speech; a->speech = s->next; free(s);
  }
  printf("play audio: mixed_frames=%llu nonzero_samples=%llu events=%u "
         "selections=%u script_calls=%u cache_bytes=%zu\n",
         (unsigned long long)a->mixer.frames,
         (unsigned long long)a->mixer.nonzero_samples, a->events, a->selections,
         a->script_calls, a->cache_bytes);
  for (unsigned i = 0; i < CACHE_SLOTS; ++i)
    free(a->cache[i].bytes);
  free(a->previous);
  free(a->delays);
  free(a->cmp);
  free(a->app);
  free(a);
}
void play_audio_pause(PlayAudio *a, int paused) {
  if (!a)
    return;
  play_audio_device_lock(a->device);
  a->mixer.paused = !!paused;
  play_audio_device_unlock(a->device);
}
void play_audio_tick(PlayAudio *a, float travel, int grounded, unsigned jumps,
                     unsigned resets, const float position[3]) {
  if (!a)
    return;
  play_audio_update(a, 1);
  play_audio_actor_moved(a, 1, position);
  PlayAudioScriptContext c = {
      .audio = a, .owner = 1, .class_mask = UINT32_MAX, .random = &a->random};
  memcpy(c.actor_position, position, 12);
  if (resets != a->resets) {
    play_audio_actor_removed(a, 1);
    a->airborne = 0;
    a->travelled = 0;
  } else {
    if (jumps != a->jumps) {
      if (vm_event(&c, 5, a->prototype_ids[2], 90, NULL))
        a->error = -1;
      a->airborne = 1;
    }
    if (grounded && !a->grounded && a->airborne) {
      if (vm_event(&c, 5, a->prototype_ids[3], 85, NULL))
        a->error = -1;
      a->airborne = 0;
    }
    if (grounded && isfinite(travel) && travel > 0) {
      a->travelled += fminf(travel, 70);
      if (a->travelled >= 70) {
        a->travelled -= 70;
        if (vm_event(&c, 5, a->prototype_ids[1], 90, NULL))
          a->error = -1;
      }
    } else
      a->travelled = 0;
  }
  a->grounded = grounded;
  a->jumps = jumps;
  a->resets = resets;
}
void play_audio_stats(PlayAudio *a, uint64_t *frames, uint64_t *nonzero,
                      unsigned *events, int *error) {
  play_audio_device_lock(a->device);
  *frames = a->mixer.frames;
  *nonzero = a->mixer.nonzero_samples;
  *events = a->events;
  *error = a->error ? a->error : play_audio_device_error(a->device);
  play_audio_device_unlock(a->device);
}

int play_audio_script_probe(PlayAudio *a) {
  if (!a)
    return -1;
  size_t id = 0;
  while (id < a->count &&
         !same_name(prototype_names[0],
                    (const char *)a->cmp + a->table.offset + id * 264))
    ++id;
  if (id == a->count)
    return -1;
  const uint8_t *record = a->cmp + a->table.offset + id * 264;
  if (record[196] != 1 || record[197] != 1)
    return -1;
  MessiahAnimationRandom rng = {{1, 2, 3}};
  PlayAudioScriptContext c = {.audio = a,
                              .owner = UINT64_C(0x7fff0001),
                              .actor_position = {7, 8, 9},
                              .class_mask = UINT32_MAX,
                              .random = &rng};
  uint32_t flags = 0;
  if (vm_event(&c, 5, (uint32_t)id, 100, NULL) ||
      vm_event(&c, 77, (uint32_t)id, 0, &flags) || !(flags & 0x4000000))
    return -1;
  for (unsigned stage = 0; stage < 2; ++stage) {
    uint64_t frames, nonzero, start;
    unsigned events;
    int error;
    play_audio_stats(a, &start, &nonzero, &events, &error);
    unsigned tries = 0;
    do {
      play_audio_device_wait(10);
      play_audio_stats(a, &frames, &nonzero, &events, &error);
      if (error || ++tries >= 300)
        return -1;
    } while (frames - start < 4096);
    if (!nonzero)
      return -1;
    if (!stage && vm_event(&c, 57, (uint32_t)id, 25, NULL))
      return -1;
  }
  if (vm_event(&c, 77, (uint32_t)id, 0, &flags) || !(flags & 0x4000000) ||
      vm_event(&c, 44, (uint32_t)id, 0, NULL) ||
      vm_event(&c, 77, (uint32_t)id, 0, &flags) || flags & 0x4000000)
    return -1;
  play_audio_update(a, 0);
  play_audio_actor_removed(a, c.owner);
  printf("script_audio_probe=PASS play/query/volume/stop/cleanup\n");
  return 0;
}
