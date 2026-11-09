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
typedef struct {
    size_t part,group,part_offset,group_offset,records_offset,record_count;
    uint16_t part_flags;
    uint8_t swapped_count;
} MessiahDcrGroup;
typedef struct {
    size_t group_count,record_count,vertex_offset,vertex_count;
} MessiahDcrGeometry;
/* Serialized geometry spans used by4679b0. Count-byte swapping is sticky across
 * parts, matching the loader's state. Records are10B; referenced vertices16B.
 * No pointer relocation, shared-table rotation, or vertex sign mutation occurs.
 * geometry validates stream/shared-table spans and the maximum nonnegative
 * vertex index with bounded work; group resolves
 * one stream after walking preceding part headers. -1 malformed/-2 budget,
 * outputs unchanged on failure and must not alias view or input file.
 * Unknown remaining sections and negative vertex references are not validated. */
int messiah_dcr_geometry(const MessiahDcr *view,size_t budget,MessiahDcrGeometry *out);
int messiah_dcr_group(const MessiahDcr *view,size_t part,size_t group,
    size_t budget,MessiahDcrGroup *out);
#endif
