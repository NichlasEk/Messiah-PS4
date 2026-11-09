#ifndef MESSIAH_DCR_MODEL_H
#define MESSIAH_DCR_MODEL_H
#include "messiah_dcr.h"
/* Owned cache-backed actor resource, not an actor instance or GPU object.
 * Fields exposed read-only through get; offsets refer to geometry/cache bytes.
 * No source buffer is retained. Nodes reside in geometry at node_offset. */
typedef struct MessiahModel MessiahModel;
typedef struct {
    const uint8_t *geometry,*cache;
    size_t geometry_size,cache_size,node_offset,node_count;
    MessiahDcrGeometry spans;
    const MessiahDcrGroup *groups;
    const MessiahDcrMaterialPart *parts;
    const MessiahDcrMaterialTexture *textures;
    const MessiahDcrVertex *vertices; /* NULL unless options flags0x40 */
    size_t part_count,texture_count;
    unsigned depth,flags;
    uint16_t material_flags; /* original468870 material+6 value */
} MessiahModelView;
/* Assemble4677c0 ->4679b0 -> optional467da0 ->cached4688d0 ->468320.
 * Work budget applies separately to each bounded traversal. Cached options0x80
 * reuse is rejected; caller supplies explicit cache and8/16-bit depth.
 * -1 invalid/unsupported, -2 budget, -3 allocation. On failure *out unchanged.
 * Success returns a new owned model; caller must destroy it. No GPU upload. */
int messiah_model_create_cached(const void *dcr,size_t dcr_size,
    const void *cache,size_t cache_size,float scale,unsigned depth,unsigned flags,
    uint16_t material_flags,size_t budget,MessiahModel **out);
const MessiahModelView *messiah_model_get(const MessiahModel *model);
void messiah_model_destroy(MessiahModel *model);
#endif
