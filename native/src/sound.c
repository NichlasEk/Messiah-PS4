#include "messiah_sound.h"
#include <math.h>
void messiah_sound_speech_tick(MessiahSoundSpeech *state, unsigned ticks) {
  if (state)
    state->countdown = ticks >= state->countdown ? 0 :
                       (uint8_t)(state->countdown - ticks);
}
int messiah_sound_duration(uint16_t *remaining, uint8_t *loop,
                            uint8_t *stopping, unsigned ticks) {
  if (!remaining || !loop || !stopping) return -1;
  if (!*remaining || !ticks) return 0;
  if (ticks < *remaining) {
    *remaining = (uint16_t)(*remaining - ticks);
    return 0;
  }
  *remaining = 0; *loop = 0; *stopping = 1;
  return 1;
}
void messiah_sound_speech_override(const MessiahSoundSpeech *state,
    uint8_t speech, uint32_t previous, uint16_t *delay) {
  if (state && speech && state->id == previous && delay)
    *delay = state->countdown;
}
uint16_t messiah_sound_speech_commit(MessiahSoundSpeech *state,
    uint8_t speech, uint32_t selected, uint16_t delay) {
  if (!state || !speech) return 0;
  uint16_t previous = state->id;
  state->id = (uint16_t)selected;
  state->countdown = (uint8_t)delay;
  return previous;
}
int messiah_sound_resource_present(const MessiahSoundInstance *instances,
                                   size_t count, uint32_t id) {
  if ((count && !instances) || count > SIZE_MAX / sizeof(*instances))
    return -1;
  for (size_t i = 0; i < count; ++i)
    if (instances[i].started == 1 && instances[i].id == id)
      return 1;
  return 0;
}
int messiah_sound_admit(uint16_t *countdown, uint16_t reload,
                        int active_resource, uint8_t force) {
  if (!countdown || active_resource < -1 || active_resource > 1)
    return -1;
  if (!force && *countdown) {
    if (*countdown < 32768)
      return 0;
    if (active_resource < 0)
      return -1;
    if (active_resource)
      return 0;
  }
  *countdown = reload;
  return 1;
}
int16_t messiah_sound_centibels(int32_t volume) {
  uint32_t raw = (uint32_t)volume * 40u - 4000u;
  int value = (int)(raw & 65535u);
  if (value >= 32768)
    value -= 65536;
  if (value < -4000)
    value = -4000;
  if (value > 0)
    value = 0;
  return (int16_t)value;
}
static int near_position(const float a[3], const float b[3]) {
  /* x87 sums Z+Y, then X without float intermediates. Unordered is a hit. */
  long double d =
      fabsl((long double)a[2] - b[2]) + fabsl((long double)a[1] - b[1]);
  d += fabsl((long double)a[0] - b[0]);
  return isnan(d) || d < (long double)0.01;
}
int messiah_sound_control(MessiahSoundInstance *instances, size_t count,
                          unsigned operation, uint32_t id, uint64_t owner,
                          uint64_t attachment, const float position[3],
                          int32_t volume, size_t *selected,
                          uint8_t *stop_buffer) {
  if (!selected || !stop_buffer || (count && !instances) ||
      count > SIZE_MAX / sizeof(*instances) ||
      (operation != 44 && operation != 57 && operation != 77) ||
      (operation == 57 && id == 65535))
    return -1;
  size_t match = SIZE_MAX;
  uint8_t stop = 0;
  if (id != 65535)
    for (size_t i = 0; i < count; ++i) {
      MessiahSoundInstance *v = instances + i;
      if (v->id != id)
        continue;
      if (operation == 57) {
        if (v->owner != owner)
          continue;
      } else if (position) {
        if (!near_position(position, v->position))
          continue;
      } else if (operation == 77) {
        if (v->owner != owner)
          continue;
      } else if (v->spatial == 1) {
        if (attachment ? v->attachment != attachment : v->owner != owner)
          continue;
      }
      match = i;
      if (operation == 57) {
        if (v->started == 1 && !volume) {
          v->loop = 0;
          v->stopping = 1;
          stop = 1;
        } else
          v->centibels = messiah_sound_centibels(volume);
      } else if (operation == 44) {
        stop = v->started == 1;
        v->loop = 0;
        v->stopping = 1;
        if (!position && v->spatial == 1) {
          if (attachment)
            v->attachment = 0;
          else
            v->owner = 0;
        }
      }
      break;
    }
  *selected = match;
  *stop_buffer = stop;
  return 0;
}
