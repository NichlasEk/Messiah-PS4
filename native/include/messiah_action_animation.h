#ifndef MESSIAH_ACTION_ANIMATION_H
#define MESSIAH_ACTION_ANIMATION_H
#include "messiah_animation.h"
#include "messiah_cmp.h"
typedef struct {
    MessiahAnimationSequence sequence;
    size_t first_part, part_count;
    uint32_t class_filter, flag_filter, speed;
    int32_t sound_id;
    uint8_t threshold, range_start, range_end, flags;
} MessiahActionAnimationGroup;
typedef struct {
    MessiahAnimation *parts;
    MessiahActionAnimationGroup *groups;
    size_t part_capacity, group_capacity;
    size_t part_count, group_count;
} MessiahActionAnimations;
/* Build archive-backed resources for a validated CMP action index entry.
 * Input, archive, and caller-owned arrays must not overlap. Retain all bytes
 * and arrays unchanged while groups are in use. No sound loading or playback.
 * 0 success, -2 capacities insufficient (counts set), -1 malformed/missing.
 * Counts only publish on 0/-2; discard array contents after other failures.
 * Empty actions succeed with zero counts. Missing archive resources fail;
 * original external-file fallback is not implemented. */
int messiah_action_animations_build(const uint8_t *, size_t, const MessiahCmpAction *,
                                    const MessiahAnimationArchive *, MessiahActionAnimations *);
#endif
