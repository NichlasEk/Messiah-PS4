#ifndef MESSIAH_SOUND_H
#define MESSIAH_SOUND_H
#include <stddef.h>
#include <stdint.h>
/* Ordered newest-first snapshots of original active sound records. Native
 * ownership tokens replace actor pointers; neither token may be dereferenced.
 */
typedef struct {
  uint32_t id;
  uint64_t owner, attachment;
  float position[3];
  int16_t centibels;
  uint8_t loop, spatial, started, stopping;
} MessiahSoundInstance;
/* Original signed16 wrap of 40*volume-4000, then clamp[-4000,0]. */
int16_t messiah_sound_centibels(int32_t volume);
/* Raw low16 Sample parameter: nonzero decrements modulo16 until zero, then
 * clears loop and sets stopping. ticks are explicit manager updates. */
int messiah_sound_duration(uint16_t *remaining, uint8_t *loop,
                            uint8_t *stopping, unsigned ticks);
typedef struct { uint16_t id; uint8_t countdown; } MessiahSoundSpeech;
void messiah_sound_speech_tick(MessiahSoundSpeech *, unsigned ticks);
/* Speech root override precedes admission; selected speech commit precedes
 * resource loading. Returns prior nonzero speech ID to stop, or zero. */
void messiah_sound_speech_override(const MessiahSoundSpeech *, uint8_t speech,
                                    uint32_t previous, uint16_t *delay);
uint16_t messiah_sound_speech_commit(MessiahSoundSpeech *, uint8_t speech,
                                      uint32_t selected, uint16_t delay);
/* Original 48a6b6 delay admission. active_resource is the low-level manager's
 * resource-presence result (0/1), or -1 when unavailable. Negative countdowns
 * need that snapshot; positive countdowns skip. force bypasses the gate.
 * Returns 1 admitted (reloads countdown), 0 skipped, -1 missing/invalid input.
 * Reload precedes variant selection and resource loading, even if they fail. */
int messiah_sound_admit(uint16_t *countdown, uint16_t reload,
                        int active_resource, uint8_t force);
/* Native manager snapshot: selected sound IDs identify registered resources,
 * independently of owner, position and shared PCM cache entries. A started
 * voice remains registered until explicit retirement, even after stop/end.
 * Requires unique resource IDs; returns 0/1, or -1 for invalid input. */
int messiah_sound_resource_present(const MessiahSoundInstance *instances,
                                   size_t count, uint32_t id);
/* 44 Stop,57 Volume,77 Playing. Position!=NULL selects the original <.01
 * Manhattan position branch for Stop/Playing; otherwise actor/attachment
 * matching applies. Volume always matches actor ownership. Array order is
 * supplied by caller; only the first match is considered. Playing ignores
 * stop flags like original48a280. Stop requests mark the instance for cleanup;
 * they do not remove it. stop_buffer reports original41ad50 dispatch.
 * 0 success (selected=SIZE_MAX on miss),-1 invalid, outputs unchanged on error.
 * Calls require serialization with playback. No spatial gain/pitch here. */
int messiah_sound_control(MessiahSoundInstance *instances, size_t count,
                          unsigned operation, uint32_t id, uint64_t owner,
                          uint64_t attachment, const float position[3],
                          int32_t volume, size_t *selected,
                          uint8_t *stop_buffer);
#endif
