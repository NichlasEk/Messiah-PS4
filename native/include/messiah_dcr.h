#ifndef MESSIAH_DCR_H
#define MESSIAH_DCR_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed immutable DCR file, before original loader pointer relocation.
 * This validates the header/node span only, not all geometry/texture sections. */
typedef struct {
    const uint8_t *data;
    size_t size,node_offset;
    uint16_t node_count;
} MessiahDcr;
typedef struct { uint8_t record[140]; } MessiahDcrNode;
int messiah_dcr_open(const void *data,size_t size,MessiahDcr *out);
/* First original loader stage4677c0. Header float+8 becomes10*scale*value;
 * each140B node scales float+0/4/8 and+16..108, and sqrt(float+136)*scale.
 * Other bytes remain opaque and unchanged. No disk offsets become pointers.
 * All outputs unchanged on failure: -1 invalid/nonfinite/overlap, -2 capacity.
 * Caller buffers must be disjoint from file and from each other. This is not
 * full model loading, skeleton pose evaluation, skinning or rendering. */
int messiah_dcr_prepare(const MessiahDcr *view,float scale,MessiahDcrNode *nodes,
    size_t capacity,float *header_value);
#endif
