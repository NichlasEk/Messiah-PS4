#include "messiah_stm.h"
#include <string.h>

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int messiah_stm_open(MessiahStm *out, const void *data, size_t size) {
    MessiahStm v;
    uint64_t table, pixels;
    uint32_t previous = 0;
    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    if (!data || size < 20) return -1;
    v.data = data;
    v.size = size;
    v.frames = le32(v.data);
    v.width = le32(v.data + 4);
    v.height = le32(v.data + 8);
    v.stream_offset = le32(v.data + 12);
    v.palette_offset = le32(v.data + 16);
    table = 20 + (uint64_t)v.frames * 4;
    pixels = (uint64_t)v.width * v.height;
    if (!v.frames || !v.width || !v.height || pixels > 16777216 ||
        table != v.palette_offset || table + 768 != v.stream_offset ||
        v.stream_offset >= size) return -1;
    for (uint32_t i = 0; i < v.frames; ++i) {
        uint32_t offset = le32(v.data + 20 + (size_t)i * 4);
        if ((!i && offset) || (i && offset <= previous) ||
            offset >= size - v.stream_offset) return -1;
        previous = offset;
    }
    *out = v;
    return 0;
}

int messiah_stm_frame(const MessiahStm *v, uint32_t frame,
                      uint8_t *output, size_t capacity) {
    size_t pos, end, used = 0, pixels;
    if (!v || !v->data || !output || frame >= v->frames) return -1;
    /* Views must come from messiah_stm_open and remain unmodified. */
    pixels = (size_t)v->width * v->height;
    if (capacity < pixels) return -1;
    pos = v->stream_offset + (size_t)le32(v->data + 20 + (size_t)frame * 4);
    end = frame + 1 == v->frames ? v->size :
          v->stream_offset + (size_t)le32(v->data + 20 + ((size_t)frame + 1) * 4);
    while (pos < end) {
        unsigned code = v->data[pos++];
        size_t count = code < 128 ? code : 256 - code;
        size_t bytes = code < 128 ? count : 1;
        if (!count || count > pixels - used || bytes > end - pos) return -1;
        if (code < 128) memcpy(output + used, v->data + pos, count);
        else memset(output + used, v->data[pos], count);
        used += count;
        pos += bytes;
    }
    return used == pixels ? 0 : -1;
}
