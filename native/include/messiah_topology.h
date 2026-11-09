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
#endif
