#ifndef MESSIAH_ANIMATION_H
#define MESSIAH_ANIMATION_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed immutable bytes; keep both archive buffers alive. */
typedef struct {
    const uint8_t *index, *data;
    size_t index_size, data_size;
} MessiahAnimationArchive;
typedef struct {
    const uint8_t *data;
    size_t size;
    uint16_t field0, track_count, sample_count;
    uint32_t field4;
} MessiahAnimation;
typedef struct { uint16_t id; float values[3]; } MessiahAnimationTrack;
/* All functions return 0 on success, -1 on malformed/missing input.
 * Outputs remain unchanged on failure. Names match exactly as in anim.idx.
 * Header/track meanings remain opaque until playback is traced. */
int messiah_animation_archive_open(MessiahAnimationArchive *, const void *, size_t,
                                    const void *, size_t);
int messiah_animation_find(const MessiahAnimationArchive *, const char *, MessiahAnimation *);
int messiah_animation_open(MessiahAnimation *, const void *, size_t);
int messiah_animation_track(const MessiahAnimation *, uint32_t, MessiahAnimationTrack *);
int messiah_animation_sample(const MessiahAnimation *, uint32_t, uint32_t, float [4]);
/* Concatenated resources as used by action preparation (440700). Parts are
 * borrowed, validated views; retain them and their bytes unchanged. */
typedef struct {
    const MessiahAnimation *parts;
    size_t part_count;
    uint16_t field0, track_count, sample_count;
    uint32_t field4;
} MessiahAnimationSequence;
int messiah_animation_sequence_open(MessiahAnimationSequence *, const MessiahAnimation *, size_t);
int messiah_animation_sequence_track(const MessiahAnimationSequence *, uint32_t, MessiahAnimationTrack *);
int messiah_animation_sequence_sample(const MessiahAnimationSequence *, uint32_t, uint32_t, float [4]);
#endif
