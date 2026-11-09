#ifndef MESSIAH_TOPOLOGY_H
#define MESSIAH_TOPOLOGY_H
#include <stddef.h>
#include <stdint.h>
typedef struct {uint32_t index[3];} MessiahTriangle;
/* Original46a940 joins two equal-sized cyclic rows. Indices refer to previous
 * row [0,count), current row [count,2*count). Closing pair emitted first;
 * degenerate triangles retained, matching original. Outputs unchanged on error.
 * Caller output must be disjoint from inputs. Return0/-1. */
int messiah_topology_rows(size_t count,MessiahTriangle *out,size_t capacity);
/* Original46a9f0 explicit unsigned16 triples, preserving callback winding.
 * byte_size bounds the serialized table; vertex_count bounds every reference.
 * This differs from the later packed renderer's reversed index storage.
 * No material, culling, LOD selection, row resampling or shared seams here. */
int messiah_topology_indexed(const void *bytes,size_t byte_size,size_t triangles,
    size_t vertex_count,MessiahTriangle *out,size_t capacity);
/* Original46bed0: advance signed-positive16.16 group cursor, stopping at an
 * intermediate row marked bit0 unless instanceflags0x100 bypasses scanning.
 * Skipped row flags lose bit1. End bounds scanning, not returned cursor.
 * Reject arithmetic overflow/zero step/short flag array before mutation.
 * out must not overlap row_flags. Return0/-1, failure leaves both unchanged. */
int messiah_topology_next_row(uint32_t current,uint32_t step,uint32_t end,
    uint32_t instance_flags,uint8_t *row_flags,size_t count,uint32_t *out);
typedef struct {uint16_t index[3],flags;uint32_t material;} MessiahPackedTriangle;
/* Original46bf50 packed join of two cyclic10Brecord streams. Bit0x100 marks
 * emitted points; each output row includes a duplicate closing point. Indices
 * use previous points first (selected+1), then current points (selected+1).
 * flags retain original triangle-run type/count, material is caller token.
 * Record flags0x60 may inspect the following record: supply a trailing10B
 * sentinel for each row, matching caller storage. All inputs immutable.
 * capacity must cover previous_count+current_count+2 temporary triangles.
 * memory_limit bounds temporary output. out/count unchanged on error. */
int messiah_topology_join(const void *previous,size_t previous_size,size_t previous_count,
    const void *current,size_t current_size,size_t current_count,uint32_t material,
    size_t memory_limit,MessiahPackedTriangle *out,size_t capacity,size_t *written);
typedef struct {uint32_t entry,owner_entry;uint8_t closing;} MessiahSeamVertex;
/* Full-selected two-part seam ordering from46c6b0. Input8B table entries use
 * u16part at0. Emits duplicated closing vertices and callback-order triangles.
 * owner_entry identifies the current owner reference for peer V selection.
 * All referenced rows/points must already be selected; LOD skipping is absent.
 * Output capacities at least matching_entries+2 vertices/matching_entries
 * triangles. Disjoint storage required; failure leaves outputs unchanged. */
int messiah_topology_seam(const void *entries,size_t bytes,size_t count,
    uint16_t owner,uint16_t peer,MessiahSeamVertex *vertices,size_t vertex_capacity,
    MessiahTriangle *triangles,size_t triangle_capacity,size_t *vertex_count,size_t *triangle_count);
#endif
