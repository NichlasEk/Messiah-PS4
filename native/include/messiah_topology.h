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
#endif
