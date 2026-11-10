#ifndef MESSIAH_PLAY_AUDIO_H
#define MESSIAH_PLAY_AUDIO_H
#include <stdint.h>
typedef struct PlayAudio PlayAudio;
/* Explicit prototype mappings from original archive names, not original sample
 * IDs/VM timing. Starts a low-volume ambient loop and owns only needed WAVs. */
PlayAudio *play_audio_create(const char *app);
void play_audio_destroy(PlayAudio *);
void play_audio_pause(PlayAudio *, int paused);
/* One simulation tick. Steps follow grounded travel (70 units/foot contact).
 * Step/wing variants use the original selection primitive with an explicit
 * prototype PRNG snapshot and class mask; original scheduler remains separate.
 * Jump starts a wing sample; landing after a jump starts Bob's landing voice.
 */
void play_audio_tick(PlayAudio *, float travel, int grounded, unsigned jumps,
                     unsigned resets);
void play_audio_stats(PlayAudio *, uint64_t *frames, uint64_t *nonzero,
                      unsigned *events, int *error);
#endif
