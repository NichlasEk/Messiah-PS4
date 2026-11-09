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
/* Produce an owned byte copy after stage4679b0 content transformations, keeping
 * offsets instead of platform pointers. Includes count-byte swaps, shared-table
 * rotations/flags and ordered vertex sign flips. Not a serialized input for the
 * geometry APIs above: count bytes are already transformed. Run once on raw data.
 * -1 malformed/alias, -2 capacity/work budget, -3 allocation failure. Output is
 * unchanged on failure. Missing shared-table match leaves it unchanged, avoiding
 * the original one-past-end read. Caller owns destination; source is immutable. */
int messiah_dcr_geometry_prepare(const MessiahDcr *view,size_t budget,
    void *destination,size_t capacity);
typedef struct { float position[3],weight; int32_t node; float normal[3]; } MessiahDcrVertex;
/* Optional original467da0 expansion from prepared16B vertices to32B records.
 * Pass vertex span/count from geometry(raw) and bytes from geometry_prepare.
 * No output on invalid span, nonfinite scale/result, alias (-1), or capacity
 * failure (-2). Field names are provisional until pose/skin consumers verified. */
int messiah_dcr_vertices(const void *prepared,size_t size,size_t offset,size_t count,
    float scale,MessiahDcrVertex *vertices,size_t capacity);
typedef struct {
    uint16_t x,y,width,height,texture,source_width,source_height;
} MessiahDcrMaterialPart;
typedef struct {
    uint16_t width,height;
    size_t palette_offset,pixel_offset;
} MessiahDcrMaterialTexture;
/* Read cached4688d0 material path (.000/max/med/min). Pixel depth is supplied by
 * loader options, NOT stale on-disk descriptor+4. Eight-bit caches carry768B RGB
 * palette then indices per texture;16-bit caches carry packed pixels only.
 * Serialized pointers are ignored. Caller-owned arrays, borrowed immutable file.
 * Returns texture count>=0, -1 invalid/alias, -2 insufficient capacity. All
 * outputs unchanged on failure. Does not perform GPU upload or UV adjustment. */
int messiah_dcr_material_cache(const void *data,size_t size,size_t part_count,
    unsigned depth,MessiahDcrMaterialPart *parts,size_t part_capacity,
    MessiahDcrMaterialTexture *textures,size_t texture_capacity);
typedef struct {
    const uint8_t *data;
    size_t size,pixel_offset,pixel_bytes;
    uint16_t width,height;
    uint8_t depth;
} MessiahDcrImage;
/* Numbered actor texture format as read by465af0. Fixed18B image header,
 * width/height at12/14, depth at16. 24-bit BGR or8-bit indices preceded by
 * 256 BGR palette triples. Trailing bytes allowed. Not a general TGA reader:
 * original ignores ID/origin/compression flags and always reverses row order. */
int messiah_dcr_image_open(const void *data,size_t size,MessiahDcrImage *out);
/* Decode original465880/465950: RGB24 or8-bit indices, top row first; indexed
 * images additionally produce256 host-endian RGB555 palette words. -1 invalid/
 * overlapping buffers, -2 capacity. Both outputs unchanged on failure. */
int messiah_dcr_image_decode(const MessiahDcrImage *view,uint8_t *pixels,
    size_t capacity,uint16_t *palette,size_t palette_capacity);
/* Original468320 UV remapping on geometry_prepare output, retaining offsets.
 * Material rectangles come from cache or completed packing. Flags0x400 forces
 * 256x256 extents. Rewrites group/shared records in original traversal order.
 * This stage is not idempotent. Output unchanged on failure: -1 invalid/alias,
 * -2 capacity/budget, -3 allocation. Caller owns destination copy. */
int messiah_dcr_uv_prepare(const void *prepared,size_t size,
    const MessiahDcrMaterialPart *parts,size_t part_count,unsigned flags,size_t budget,
    void *destination,size_t capacity);
/* Original renderer404d30 palette conversion: exactly256 RGB24 or RGB555
 * entries to numeric0xFFRRGGBB. RGB555 expands by shifting, not replication;
 * bit15 is ignored. All entries including black/index0 remain opaque here.
 * Transparency belongs to later upload/draw state, not this conversion.
 * Disjoint buffers; return0/-1invalid/-2capacity; unchanged output on error. */
int messiah_dcr_palette_argb(const void *data,size_t size,unsigned depth,
    uint32_t *out,size_t capacity);
/* Original425f60 indexed32-bit-palette to16-bit atlas path (4268f0).
 * Alpha is discarded; upload color key0 applies to this quantized RGB555. */
uint16_t messiah_dcr_argb_rgb555(uint32_t argb);
#endif
