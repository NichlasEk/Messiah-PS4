#define _POSIX_C_SOURCE 200809L
#include "messiah_world_actor.h"
#include "play_audio.h"
#include "play_audio_device.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
struct PlayAudioDevice {
  MessiahAudioMixer *mixer;
};
static MessiahAudioMixer *mixed;
PlayAudioDevice *play_audio_device_open(MessiahAudioMixer *m) {
  PlayAudioDevice *d = malloc(sizeof *d);
  assert(d);
  d->mixer = m;
  mixed = m;
  return d;
}
void play_audio_device_close(PlayAudioDevice *d) {
  free(d);
  mixed = NULL;
}
void play_audio_device_lock(PlayAudioDevice *d) { (void)d; }
void play_audio_device_unlock(PlayAudioDevice *d) { (void)d; }
int play_audio_device_error(PlayAudioDevice *d) {
  (void)d;
  return 0;
}
void play_audio_device_wait(unsigned ms) {
  (void)ms;
  int16_t out[1024];
  messiah_audio_mix(mixed, out, 512);
}
static void put32(uint8_t *p, uint32_t n) {
  for (unsigned i = 0; i < 4; ++i)
    p[i] = (uint8_t)(n >> (8 * i));
}
static void save(const char *root, const char *name, const void *bytes,
                 size_t size) {
  char path[1024];
  assert(snprintf(path, sizeof path, "%s/%s", root, name) > 0);
  FILE *f = fopen(path, "wb");
  assert(f);
  assert(fwrite(bytes, 1, size, f) == size);
  assert(!fclose(f));
}
static void path_remove(const char *root, const char *name, int directory) {
  char path[1024];
  snprintf(path, sizeof path, "%s/%s", root, name);
  assert(!(directory ? rmdir(path) : unlink(path)));
}
static int direction(void *ctx, uint16_t mode, uint32_t mask) {
  uint32_t *flags = ctx;
  if (mode == 38)
    *flags &= ~mask;
  else {
    assert(mode == 36);
    *flags |= mask;
  }
  return 0;
}
static int run_vm(PlayAudioScriptContext *ctx, unsigned type, uint32_t id,
               int volume, uint32_t *flags, int variable, int parameter,
               MessiahWorldActors *world, uint64_t actor) {
  uint8_t op[32] = {0}, cmd[32] = {0}, local[8] = {0};
  op[0] = (uint8_t)type;
  op[2] = (uint8_t)parameter;
  op[3] = (uint8_t)((unsigned)parameter >> 8);
  put32(op + 4, id);
  unsigned at = type == 57 ? 8 : 10;
  op[at] = (uint8_t)volume;
  op[at + 1] = (uint8_t)((unsigned)volume >> 8);
  if (type != 57 && !variable)
    op[8] = op[9] = 255;
  local[2] = 2;
  put32(local + 4, 0xfeed0001);
  cmd[3] = 255;
  cmd[16] = 1;
  MessiahCommandLinks link = {SIZE_MAX, SIZE_MAX, SIZE_MAX};
  MessiahCmpCommand command = {{0, 32}, 0, 1};
  MessiahCmpSpan span = {0, 32};
  MessiahCmpProgram p = {cmd, &link, &command, &span, 1, 1, 1, 1, {0, 32}};
  MessiahMutableScalarScope scope = {.locals = local, .local_count = 1};
  MessiahScriptCalls calls = {.context = flags,
                              .sound_context = ctx,
                              .max_call_depth = 1,
                              .direction = direction,
                              .sound_available = 1,
                              .sound = play_audio_script,
                              .sound_playing = play_audio_script_playing};
  size_t budget = 10;
  MessiahScalarRun report;
  if (world)
    return messiah_world_actor_run_script(world, actor, op, 32, &p, NULL,
                                          &calls, &budget, &report);
  return messiah_run_script_calls(op, 32, &p, &scope, NULL, &calls, &budget,
                                  &report);
}
static int run_parameter(PlayAudioScriptContext *ctx, unsigned type, uint32_t id,
               int volume, uint32_t *flags, int variable, int parameter) {
  return run_vm(ctx, type, id, volume, flags, variable, parameter, NULL, 0);
}
static int run(PlayAudioScriptContext *ctx, unsigned type, uint32_t id,
               int volume, uint32_t *flags, int variable) {
  return run_parameter(ctx, type, id, volume, flags, variable, 0);
}
static int16_t pcm(void) {
  int16_t output[8];
  messiah_audio_mix(mixed, output, 4);
  assert(output[0] == output[1]);
  return output[0];
}
static int resolve(void *ctx, uint32_t token, float out[3]) {
  assert(token == 0xfeed0001);
  memcpy(out, ctx, 12);
  return 0;
}
int main(void) {
  char root[] = "/tmp/messiah-audio-binding-XXXXXX";
  assert(mkdtemp(root));
  char path[1024];
  snprintf(path, sizeof path, "%s/pc", root);
  assert(!mkdir(path, 0700));
  snprintf(path, sizeof path, "%s/pc/sound", root);
  assert(!mkdir(path, 0700));
  enum { RECORDS = 67 };
  uint8_t cmp[44 + RECORDS * 264 + 28] = {0};
  put32(cmp, RECORDS);
  const char *names[] = {"A.WAV", "B.WAV", "ABSENT.WAV"};
  for (unsigned i = 0; i < RECORDS; ++i) {
    uint8_t *r = cmp + 44 + i * 264;
    if (i < 3)
      strcpy((char *)r, names[i]);
    else
      snprintf((char *)r, 120, "C%u.WAV", i);
    r[125] = 200;
    r[196] = 1;
    r[197] = i == 0;
    put32(r + 140, i);
    put32(r + 212, UINT32_MAX);
  }
  uint8_t index[(RECORDS - 1) * 128] = {0};
  strcpy((char *)index, "A.WAV");
  strcpy((char *)index + 128, "B.WAV");
  put32(index + 124, 48);
  put32(index + 248, 48);
  put32(index + 252, 48);
  for (unsigned i = 3; i < RECORDS; ++i) {
    uint8_t *entry = index + (i - 1) * 128;
    snprintf((char *)entry, 120, "C%u.WAV", i);
    put32(entry + 124, 48);
  }
  uint8_t wave[48] = {'R', 'I', 'F', 'F', 40,   0,    0,    0,   'W', 'A',
                      'V', 'E', 'f', 'm', 't',  ' ',  16,   0,   0,   0,
                      1,   0,   1,   0,   0x80, 0xbb, 0,    0,   0,   0x77,
                      1,   0,   2,   0,   16,   0,    'd',  'a', 't', 'a',
                      4,   0,   0,   0,   0x10, 0x27, 0x10, 0x27};
  uint8_t data[96];
  memcpy(data, wave, 48);
  memcpy(data + 48, wave, 48);
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  save(root, "pc/sound/seffx.idx", index, sizeof index);
  save(root, "pc/sound/seffx.dta", data, sizeof data);
  PlayAudio *a = play_audio_create_ex(root, 0);
  assert(a);
  PlayAudioScriptContext c = {.audio = a,
                              .owner = 11,
                              .actor_position = {1, 2, 3},
                              .class_mask = UINT32_MAX};
  uint32_t flags = 0;
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  assert(!run(&c, 77, 0, 0, &flags, 0) && (flags & 0x4000000));
  assert(!run(&c, 57, 0, 25, &flags, 0));
  assert(pcm() == 316);
  c.owner = 22;
  assert(!run(&c, 5, 0, 50, &flags, 0));
  assert(pcm() == 1316);
  c.owner = 11;
  assert(!run(&c, 57, 0, 100, &flags, 0));
  assert(pcm() == 11000);
  c.owner = 22;
  assert(!run(&c, 44, 0, 0, &flags, 0));
  assert(pcm() == 10000);
  assert(!run(&c, 77, 0, 0, &flags, 0) && !(flags & 0x4000000));
  c.owner = 11;
  assert(!run(&c, 77, 0, 0, &flags, 0) && (flags & 0x4000000));
  assert(run(&c, 5, 2, 100, &flags, 0));
  assert(pcm() == 10000); /* Missing file preserves live sound. */
  assert(run(&c, 5, 0, 100, &flags, 1)); /* No raw-pointer fallback. */
  float point[3] = {4, 5, 6};
  c.position = resolve;
  c.position_context = point;
  c.owner = 33;
  assert(!run(&c, 5, 1, 100, &flags, 1));
  assert(pcm() == 20000);
  assert(!run(&c, 77, 1, 0, &flags, 1) && (flags & 0x4000000));
  assert(!run(&c, 77, 1, 0, &flags, 0) && !(flags & 0x4000000));
  assert(!run(&c, 44, 1, 0, &flags, 1));
  assert(pcm() == 10000);
  play_audio_update(a, 0);
  play_audio_actor_removed(a, 11);
  assert(!pcm());
  /* Nonspatial actor stop ignores owner, and its query remains true until
   * cleanup. */
  c.owner = 44;
  assert(!run(&c, 5, 1, 100, &flags, 0));
  c.owner = 99;
  assert(!run(&c, 44, 1, 0, &flags, 0));
  c.owner = 44;
  assert(!run(&c, 77, 1, 0, &flags, 0) && (flags & 0x4000000));
  assert(!pcm());
  play_audio_update(a, 0);
  assert(!run(&c, 77, 1, 0, &flags, 0) && !(flags & 0x4000000));
  /* A world-supplied actor/position overrides a shared adapter context. */
  c.owner = 999;
  MessiahScriptSound world_request = {.type = 5,
                              .id = 0,
                              .volume = 100,
                              .actor_position = 1,
                              .enabled = 1,
                              .position_valid = 1,
                              .position = {7, 8, 9},
                              .owner = 55};
  assert(!play_audio_script(&c, &world_request));
  assert(pcm() == 10000);
  world_request.type = 77;
  int active = 0;
  assert(!play_audio_script_playing(&c, &world_request, &active) && active);
  world_request.type = 57;
  world_request.volume = 25;
  assert(!play_audio_script(&c, &world_request));
  assert(pcm() == 316);
  play_audio_actor_removed(a, 55);
  assert(!pcm());
  /* Capacity error must preserve all existing looping voices. */
  for (unsigned i = 0; i < 32; ++i) {
    c.owner = 100 + i;
    assert(!run(&c, 5, 0, 1, &flags, 0));
  }
  c.owner = 500;
  assert(run(&c, 5, 0, 100, &flags, 0));
  for (unsigned i = 0; i < 32; ++i)
    play_audio_actor_removed(a, 100 + i);
  assert(!pcm());
  /* More resources than cache slots: completed voices release eviction pins. */
  for (unsigned id = 3; id < RECORDS; ++id) {
    c.owner = 1000 + id;
    assert(!run(&c, 5, id, 100, &flags, 0));
    assert(pcm() == 10000);
    play_audio_actor_removed(a, c.owner);
    assert(!pcm());
  }
  MessiahWorldActors *world;
  assert(!messiah_world_actors_create(1, 100000, &world));
  assert(!play_audio_attach_world(a, world));
  messiah_world_actors_destroy(world); /* Audio must forget the freed world. */
  play_audio_destroy(a);
  /* Positive delay and natural completion are explicit update stages. */
  cmp[44 + 2 * 264 + 200] = 2;
  cmp[44 + 216] = 2;
  cmp[44 + 264 + 196] = 0;
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  a = play_audio_create_ex(root, 0);
  assert(a);
  c.audio = a;
  PlayAudioScriptContext unavailable = {.audio = a};
  MessiahScriptSound skipped = {
      .type = 5, .id = 2, .parameter = 7, .enabled = 1};
  assert(!play_audio_script(&unavailable, &skipped));
  c.owner = 1;
  /* Original reload occurs before resource/position failure. A retry during
   * cooldown is skipped even if the first request could not start a voice. */
  c.position = NULL;
  assert(run(&c, 5, 0, 100, &flags, 1));
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(!pcm());
  play_audio_update(a, 2);
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  play_audio_update(a, 1);
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  play_audio_update(a, 1);
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 20000);
  play_audio_actor_removed(a, 1);
  c.owner = 2;
  assert(!run(&c, 5, 1, 100, &flags, 0));
  pcm();
  assert(!run(&c, 77, 1, 0, &flags, 0) && (flags & 0x4000000));
  play_audio_update(a, 0);
  assert(!run(&c, 77, 1, 0, &flags, 0) && !(flags & 0x4000000));
  assert(!messiah_world_actors_create(1, 100000, &world));
  assert(!play_audio_attach_world(a, world));
  play_audio_destroy(a); /* Audio unregisters before world is freed. */
  messiah_world_actors_destroy(world);
  /* Negative delay queries registered resource IDs, across owners. Stop/end
   * remain visible until the owned manager's explicit retirement stage. */
  cmp[44 + 216] = cmp[44 + 217] = 255;
  cmp[44 + 218] = 0;
  cmp[44 + 219] = 128;
  strcpy((char *)cmp + 44 + 264, "A.WAV"); /* Same PCM, distinct ID. */
  cmp[44 + 264 + 216] = cmp[44 + 264 + 217] = 255;
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  a = play_audio_create_ex(root, 0);
  assert(a);
  c.audio = a;
  c.owner = 1;
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  c.owner = 2;
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000); /* Different actor cannot bypass resource gate. */
  play_audio_update(a, 100000); /* Negative sentinel is not a tick counter. */
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  assert(!run(&c, 5, 1, 100, &flags, 0));
  assert(pcm() == 20000); /* Same file does not imply same resource. */
  assert(!run(&c, 5, 1, 100, &flags, 0));
  assert(pcm() == 10000); /* Natural completion still gates until update. */
  play_audio_update(a, 0);
  assert(!run(&c, 5, 1, 100, &flags, 0));
  assert(pcm() == 20000);
  c.owner = 1;
  assert(!run(&c, 44, 0, 0, &flags, 0));
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(!pcm()); /* Stop clears spatial owner, but not registered resource. */
  play_audio_update(a, 0);
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000);
  play_audio_actor_removed(a, 1);
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 10000); /* Owner removal retires its resource immediately. */
  play_audio_destroy(a);
  /* A root that always selects another ID does not register the root itself. */
  cmp[44 + 125] = 100;
  put32(cmp + 44 + 212, 1); /* Does not match explicit class zero. */
  put32(cmp + 44 + 208, 1);
  cmp[44 + 264 + 196] = 1;
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  a = play_audio_create_ex(root, 0);
  assert(a);
  c.audio = a;
  c.class_mask = 0;
  MessiahAnimationRandom random = {{1, 2, 3}};
  c.random = &random;
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(!run(&c, 5, 0, 100, &flags, 0));
  assert(pcm() == 20000);
  assert(!run(&c, 5, 1, 100, &flags, 0)); /* Initial zero admits once. */
  assert(!run(&c, 5, 1, 100, &flags, 0)); /* Now resource-gated. */
  assert(pcm() == 30000);
  play_audio_destroy(a);
  put32(cmp + 44 + 264 + 140, 0); /* Duplicate identity must fail closed. */
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  assert(!play_audio_create_ex(root, 0));
  put32(cmp + 44 + 264 + 140, 1);
  for (unsigned i = 0; i < 4; ++i) {
    uint8_t *r = cmp + 44 + i * 264;
    r[123] = i != 0;
    r[125] = 200; r[196] = r[197] = 1; r[200] = 0;
    memset(r + 216, 0, 4);
    put32(r + 136, 0);
  }
  cmp[44 + 264 + 216] = 2;
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  a = play_audio_create_ex(root, 0); assert(a); c.audio = a; c.owner = 1;
  assert(!run_parameter(&c, 5, 0, 100, &flags, 0, 2));
  assert(pcm() == 10000);
  play_audio_update(a, 0); assert(pcm() == 10000);
  play_audio_update(a, 1); assert(pcm() == 10000);
  play_audio_update(a, 1); assert(!pcm());
  assert(!run(&c, 77, 0, 0, &flags, 0) && (flags & 0x4000000));
  play_audio_update(a, 0);
  assert(!run(&c, 77, 0, 0, &flags, 0) && !(flags & 0x4000000));
  assert(!run_parameter(&c, 5, 0, 100, &flags, 0, -1));
  play_audio_update(a, 65534); assert(pcm() == 10000);
  play_audio_update(a, 1); assert(!pcm());
  play_audio_update(a, 0);
  /* Replacement selects only the previous speech of this spatial owner. */
  assert(!run(&c, 5, 1, 100, &flags, 0));
  assert(!run(&c, 5, 1, 100, &flags, 0)); assert(pcm() == 10000);
  play_audio_update(a, 2);
  c.owner = 2;
  assert(!run(&c, 5, 1, 100, &flags, 0)); assert(pcm() == 20000);
  c.owner = 1;
  assert(!run(&c, 5, 3, 100, &flags, 0)); assert(pcm() == 20000);
  assert(run(&c, 5, 2, 100, &flags, 0)); /* Missing speech still replaces. */
  assert(pcm() == 10000);
  play_audio_actor_removed(a, 2); assert(!pcm());
  play_audio_update(a, 0);
  assert(!run(&c, 5, 1, 100, &flags, 0)); assert(!pcm());
  play_audio_update(a, 2); /* Other actor had reloaded the root cooldown. */
  assert(!run(&c, 5, 1, 100, &flags, 0)); assert(pcm() == 10000);
  play_audio_actor_removed(a, 1); assert(!pcm());
  play_audio_update(a, 2);
  assert(!run(&c, 5, 1, 100, &flags, 0)); assert(pcm() == 10000);
  assert(!messiah_world_actors_create(1, 100000, &world));
  assert(play_audio_attach_world(a, world) == -1); /* No silent state migration. */
  messiah_world_actors_destroy(world);
  assert(pcm() == 10000);
  play_audio_destroy(a);
  cmp[44 + 197] = 0;
  save(root, "Messiah.cmp", cmp, sizeof cmp);
  a = play_audio_create_ex(root, 0); assert(a); c.audio = a;
  assert(!run_parameter(&c, 5, 0, 100, &flags, 0, 1));
  play_audio_update(a, 1);
  assert(pcm() == 10000); /* Original nonspatial expiry has no backend stop. */
  play_audio_actor_removed(a, c.owner);
  play_audio_destroy(a);
  /* Real owned actors, world VM forwarding, and audio-device-independent state. */
  static const char model_path[] = "PC\\X.DCR";
  uint8_t actors[44 + 542 + sizeof model_path + 56] = {0};
  size_t header = 44, program = header + 542 + sizeof model_path;
  actors[12] = actors[20] = 1; actors[header] = sizeof model_path;
  actors[header + 4] = 2; actors[header + 0x33] = 0x3e;
  actors[header + 9] = 25; actors[header + 0x104] = 0x10;
  actors[header + 0x34] = 235; actors[header + 0x3c] = 100;
  memcpy(actors + header + 542, model_path, sizeof model_path);
  actors[program + 4] = 2; actors[program + 6] = 7;
  uint8_t geometry[200] = {0}, model_cache[2] = {0};
  geometry[28] = 1; geometry[32] = 44; geometry[36] = 184;
  geometry[56] = geometry[57] = 255;
  MessiahModel *model = NULL;
  assert(!messiah_model_create_cached(geometry, sizeof geometry, model_cache, 2,
                                       .125f, 8, 0, 0x80, 1000, &model));
  assert(!messiah_world_actors_create(3, 100000, &world));
  uint64_t first, second, third; float origin[3] = {1, 2, 3};
  assert(!messiah_world_actor_spawn(world, actors, sizeof actors, 7, model,
                                    0, 1, 1, origin, 100000, &first));
  assert(!messiah_world_actor_spawn(world, actors, sizeof actors, 7, model,
                                    0, 1, 2, origin, 100000, &second));
  assert(!messiah_world_actor_spawn(world, actors, sizeof actors, 7, model,
                                    0, 1, 3, origin, 100000, &third));
  MessiahWorldActor *x = messiah_world_actor_get(world, first);
  MessiahWorldActor *y = messiah_world_actor_get(world, second);
  MessiahWorldActor *z = messiah_world_actor_get(world, third);
  assert(!x->speech.id && !x->speech.countdown);
  a = play_audio_create_ex(root, 0); assert(a); c.audio = a;
  assert(!play_audio_attach_world(a, world));
  assert(!run_vm(&c, 5, 1, 100, &flags, 0, 0, world, first));
  assert(x->speech.id == 1 && x->speech.countdown == 2);
  assert(pcm() == 10000);
  play_audio_update(a, 100);
  assert(x->speech.countdown == 2); /* Device ticks must not tick actors. */
  assert(!run_vm(&c, 5, 1, 100, &flags, 0, 0, world, first));
  assert(pcm() == 10000);
  x->attached_next = second; y->attached_next = third;
  y->speech = (MessiahSoundSpeech){3, 1};
  z->speech = (MessiahSoundSpeech){7, 255};
  assert(messiah_world_actor_step_speech(world, first, 2) == -2);
  assert(x->speech.countdown == 2 && y->speech.countdown == 1 && z->speech.countdown == 255);
  z->attached_next = first;
  assert(messiah_world_actor_step_speech(world, first, 100) == -2);
  assert(x->speech.countdown == 2 && y->speech.countdown == 1);
  z->attached_next = UINT64_MAX;
  assert(messiah_world_actor_step_speech(world, first, 100) != 0);
  assert(z->speech.countdown == 255);
  z->attached_next = 0;
  assert(!messiah_world_actor_step_speech(world, first, 3));
  assert(x->speech.countdown == 1 && y->speech.countdown == 0 && z->speech.countdown == 254);
  assert(x->speech.id == 1 && y->speech.id == 3 && z->speech.id == 7);
  x->attached_next = 0;
  assert(!messiah_world_actor_step_speech(world, first, 1));
  assert(!x->speech.countdown && z->speech.countdown == 254);
  assert(!run_vm(&c, 5, 1, 100, &flags, 0, 0, world, first));
  assert(pcm() == 10000); /* Prior speech replaced after actor countdown. */
  play_audio_destroy(a);
  assert(x->speech.id == 1 && x->speech.countdown == 2);
  a = play_audio_create_ex(root, 0); assert(a); c.audio = a;
  assert(!play_audio_attach_world(a, world));
  assert(x->speech.id == 1 && x->speech.countdown == 2);
  assert(!run_vm(&c, 5, 3, 100, &flags, 0, 0, world, second));
  assert(y->speech.id == 3 && x->speech.id == 1);
  /* Original attachment inserts before existing children and removes only
   * the child from its supplied ordered active list. Speech stays per actor. */
  x->attached_next = third; y->attached_next = 0; z->attached_next = 0;
  x->actor.core.type = 0; y->actor.core.type = 16; z->actor.core.type = 0;
  y->actor.state = 0x12340100; y->rotation_delta[0] = 10;
  assert(!messiah_world_player_select(world, second, 10));
  uint64_t ordered[] = {second, first};
  MessiahWorldActiveList active_lists[2] = {{ordered, 2}, {NULL, 0}};
  MessiahWorldActor before_x = *x, before_y = *y, before_z = *z;
  assert(messiah_world_actor_attach(world, first, second, -1, 0, active_lists, 3) == -4);
  assert(messiah_world_actor_attach(world, first, second, -1, -1, active_lists, 2) == -2);
  assert(messiah_world_actor_attach(world, first, first, -1, -1, active_lists, 3) == -1);
  ordered[1] = second;
  assert(messiah_world_actor_attach(world, first, second, -1, -1, active_lists, 3) == -1);
  ordered[1] = first;
  z->attached_next = first;
  assert(messiah_world_actor_attach(world, first, second, -1, -1, active_lists, 3) == -1);
  z->attached_next = 0;
  assert(!memcmp(x, &before_x, sizeof *x) && !memcmp(y, &before_y, sizeof *y));
  assert(!memcmp(z, &before_z, sizeof *z) && active_lists[0].count == 2);
  assert(!messiah_world_actor_attach(world, first, second, -1, -1, active_lists, 3));
  assert(x->attached_next == second && y->attached_next == third);
  assert(y->animation_source == first && y->model_orientation_source == first);
  assert(y->attachment_mode == 65535 && y->actor.state == 0x12350000);
  assert(!y->rotation_delta[0] && !y->rotation_delta[1] && !y->rotation_delta[2]);
  assert(active_lists[0].count == 1 && ordered[0] == first);
  assert(!memcmp(&x->speech, &before_x.speech, sizeof x->speech));
  assert(!memcmp(&y->speech, &before_y.speech, sizeof y->speech));
  assert(!messiah_world_actor_step_speech(world, first, 3));
  assert(x->speech.countdown == 1 && z->speech.countdown == 253);
  messiah_world_actors_destroy(world); /* Invalidates audio world safely. */
  assert(!pcm());
  play_audio_destroy(a);
  messiah_model_destroy(model);
  path_remove(root, "pc/sound/seffx.idx", 0);
  path_remove(root, "pc/sound/seffx.dta", 0);
  path_remove(root, "Messiah.cmp", 0);
  path_remove(root, "pc/sound", 1);
  path_remove(root, "pc", 1);
  assert(!rmdir(root));
  puts("VM->owned bank->mixer: multi-owner, volume, stop/query, cache "
       "lifetime, missing assets, capacity, delay PASS");
  return 0;
}
