#ifndef MESSIAH_STM_H
#define MESSIAH_STM_H
#include <stddef.h>
#include <stdint.h>

/* Borrowed, immutable input. Keep data alive for the lifetime of this view. */
typedef struct {
    const uint8_t *data;
    size_t size;
    uint32_t frames, width, height, stream_offset, palette_offset;
} MessiahStm;

/* Return 0 on success; -1 for invalid arguments or malformed data. */
int messiah_stm_open(MessiahStm *view, const void *data, size_t size);
int messiah_stm_frame(const MessiahStm *view, uint32_t frame,
                      uint8_t *output, size_t capacity);
#endif
