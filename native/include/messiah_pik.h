#ifndef MESSIAH_PIK_H
#define MESSIAH_PIK_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint32_t frames,width,height; } MessiahPikInfo;
/* Decode one packed PIK frame into width*height bytes, row-major. These are
 * original byte samples, not RGBA. Caller initializes the destination: original
 * zero control leaves the rest of this and subsequent rows untouched.
 * Input/output/info must be disjoint. No allocation. Validates selected frame
 * before writing; malformed streams/insufficient capacity preserve outputs.
 * Returns0 on success,-1 on invalid input. Other frames are not decoded. */
int messiah_pik_frame(const uint8_t *data,size_t size,size_t frame,
    uint8_t *pixels,size_t capacity,MessiahPikInfo *info);
/* Original425f60 indexed8/palette16 -> RGB24 path. Exactly256 little-endian
 * RGB555 entries; bit15 ignored, channels0..248. No inferred alpha/color-key
 * or blend state. Disjoint buffers, failure atomic, no allocation. */
int messiah_pik_palette_rgb(const uint8_t *palette,size_t palette_size,
    const uint8_t *indices,size_t count,uint8_t *rgb,size_t capacity);
typedef struct MessiahPikImage MessiahPikImage;
typedef struct {
    MessiahPikInfo info;
    const uint8_t *rgb;
    size_t bytes;
} MessiahPikFrameView;
/* Own all decoded frames and RGB pixels; source buffers may be freed on return.
 * Unwritten compressed pixels initialize to palette index0 by explicit policy.
 * Budget covers peak object+RGB+temporary index buffer (not borrowed inputs).
 * 0 success,-1 invalid,-2 budget/size overflow,-3 allocation; preserves *out
 * on failure. No atlas/GPU/blend state or automatic global resource caching. */
int messiah_pik_image_create(const uint8_t *data,size_t size,
    const uint8_t *palette,size_t palette_size,size_t budget,MessiahPikImage **out);
/* Single-threaded reference ownership; each successful retain needs release.
 * Views remain valid while any owning reference survives; never free views. */
int messiah_pik_image_retain(MessiahPikImage *image);
void messiah_pik_image_release(MessiahPikImage *image);
/* 0 success,-1 invalid index/input, preserving view on failure. */
int messiah_pik_image_frame(const MessiahPikImage *image,size_t frame,
    MessiahPikFrameView *view);
#endif
