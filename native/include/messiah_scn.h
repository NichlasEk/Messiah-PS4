#ifndef MESSIAH_SCN_H
#define MESSIAH_SCN_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed immutable SCN bytes; original writes runtime pointers into this file
 * buffer. Native code never does so. Data must outlive the view. */
typedef struct { const uint8_t *data;size_t size;uint16_t count; } MessiahScn;
typedef struct {
    uint16_t id,owner_flags;
    char filename[16];
    uint8_t initial_spawn,initial_load,enabled,serialized_loaded;
    uint8_t opaque[4]; /* +24..27, not yet interpreted */
    uint32_t serialized_model,serialized_next; /* opaque disk words, never pointers */
} MessiahScnEntry;
/* Validates marker127, exact 8+count*36 size, and nonempty terminated filenames.
 * No sequential-ID assumption: record+2 is owner_flags, NOT upper index bits.
 * 0 success, -1 invalid; view unchanged on failure. */
int messiah_scn_open(const void *data,size_t size,MessiahScn *out);
int messiah_scn_entry(const MessiahScn *view,size_t index,MessiahScnEntry *out);
/* Initial owned state before resource loading. Original481022 clearsloaded,
 * writes byte25=255; optional selected scene overrides spawn/load bytes.
 * selected=SIZE_MAX retains disk defaults, otherwise must be in range.
 * Runtime model/next pointers are excluded; next is an index or SIZE_MAX.
 * Outputs unchanged on failure. This does not load or enable a scene. */
typedef struct {
    MessiahScnEntry entry;
    size_t next;
    uint8_t loaded;
} MessiahScnInitial;
int messiah_scn_initial(const MessiahScn *view,size_t index,size_t selected,
    MessiahScnInitial *out);
#endif
