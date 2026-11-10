#include "messiah_audio.h"
static uint32_t word32(const uint8_t *p) {
  return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
         (uint32_t)p[3] << 24;
}
int messiah_sound_select(const void *records, size_t count, uint32_t id,
                         uint32_t class_mask, int32_t percent,
                         uint32_t previous, int32_t mode, size_t budget,
                         size_t *selected) {
  if (!records || !selected || count > SIZE_MAX / 264 || id >= count)
    return -1;
  const uint8_t *table = records;
  size_t current = id;
  int linked = 0;
  if (table[current * 264 + 125] == 200) {
    *selected = current;
    return 0;
  }
  if (mode == 2)
    percent = 100;
  for (;;) {
    if (!budget--)
      return -2;
    if (current >= count)
      return -1;
    const uint8_t *r = table + current * 264;
    uint32_t mask = word32(r + 212), sex = mask & 0x6000;
    int matches =
        mask == UINT32_MAX ||
        ((!sex || sex == (class_mask & 0x6000)) && (mask & class_mask) == mask);
    if (!matches) {
      if (linked)
        ++current;
      else {
        current = word32(r + 208);
        linked = 1;
      }
      continue;
    }
    unsigned threshold = r[125];
    if (threshold == 100 || threshold == 200) {
      *selected = current;
      return 0;
    }
    size_t predecessor = SIZE_MAX;
    while (percent > (int32_t)threshold) {
      if (!budget--)
        return -2;
      predecessor = current;
      if (linked)
        ++current;
      else {
        current = word32(table + current * 264 + 208);
        linked = 1;
      }
      if (current >= count)
        return -1;
      threshold = table[current * 264 + 125];
    }
    r = table + current * 264;
    if (word32(r + 140) == previous && !r[122] && mode != 2) {
      if (predecessor != SIZE_MAX)
        current = predecessor;
      else if (linked)
        ++current;
      else
        current = word32(r + 208);
      if (current >= count)
        return -1;
    }
    *selected = current;
    return 0;
  }
}
