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
#endif
