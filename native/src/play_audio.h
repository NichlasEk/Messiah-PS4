#ifndef MESSIAH_PLAY_AUDIO_H
#define MESSIAH_PLAY_AUDIO_H
#include "messiah_action_animation.h"
#include "messiah_runtime.h"
#include <stdint.h>
typedef struct PlayAudio PlayAudio;
struct MessiahWorldActors;
/* Optional simulation-thread probe. The caller owns the trace until detached. */
typedef struct { uint32_t sample; unsigned requests, starts; } PlaySampleTrace;
void play_audio_trace_sample(PlayAudio *,PlaySampleTrace *);
enum { PLAY_AUDIO_PROTOTYPE = 1 };
/* Bounded lazy WAV cache (64entries/64MiB),32voices, SDL or SceAudioOut.
 * Calls, except device mixing, belong to one simulation thread. Asset I/O is
 * outside the mixer lock. Every Wave stays owned until its voices retire. */
PlayAudio *play_audio_create(const char *app);
PlayAudio *play_audio_create_ex(const char *app, unsigned flags);
void play_audio_destroy(PlayAudio *);
void play_audio_pause(PlayAudio *, int paused);
typedef struct {
  PlayAudio *audio;
  uint64_t owner;
  float actor_position[3];
  uint32_t class_mask; /* Resolved actor/linked class snapshot. */
  int32_t mode;
  MessiahAnimationRandom
      *random; /* Required only when selection consumes RNG. */
  void *position_context;
  int (*position)(void *, uint32_t token, float output[3]);
} PlayAudioScriptContext;
/* Bind these to MessiahScriptCalls.sound/sound_playing, with sound_context
 * pointing to a live per-actor context. Raw position tokens require resolver.
 * Negative delays gate on selected-resource presence until explicit retirement.
 * Sample parameter retains low16 duration; speech has bounded per-owner state.
 * Nominal-rate stereo playback; distance/pan/reverb/random pitch are pending.
 */
int play_audio_script(void *context, const MessiahScriptSound *request);
int play_audio_script_playing(void *context, const MessiahScriptSound *request,
                              int *playing);
/* Explicit cleanup/delay stage: retire finished/stopped voices, advance sound
 * durations and positive delays by supplied ticks. Standalone banks also tick
 * their speech states; attached worlds use messiah_world_actor_step_speech.
 * Expired spatial voices stop and retire on the next cleanup. Nonspatial expiry
 * changes metadata only, matching the original branch. Not an original scheduler.
 */
void play_audio_update(PlayAudio *, unsigned ticks);
void play_audio_actor_removed(PlayAudio *, uint64_t owner);
/* Optional automatic owner cleanup. Attached speech state belongs to the world
 * actor and survives audio teardown. Either destruction order is supported.
 * Banks with standalone speech states must not attach: no implicit migration.
 * Prototype diagnostic owner tokens cannot share a real world's namespace. */
int play_audio_attach_world(PlayAudio *, struct MessiahWorldActors *);
void play_audio_detach_world(PlayAudio *);
void play_audio_actor_moved(PlayAudio *, uint64_t owner,
                            const float position[3]);
/* Prototype event timing; now dispatches real VM Sample operations to above
 * callbacks. owner1 and independent RNG{1,2,3} are explicit diagnostic choices.
 */
void play_audio_tick(PlayAudio *, float travel, int grounded, unsigned jumps,
                     unsigned resets, const float position[3]);
void play_audio_stats(PlayAudio *, uint64_t *frames, uint64_t *nonzero,
                      unsigned *events, int *error);
/* Bounded end-to-end VM play/query/volume/stop/cleanup check using original
 * assets on the actual device. Intended for opt-in diagnostic runs only. */
int play_audio_script_probe(PlayAudio *);
#endif
