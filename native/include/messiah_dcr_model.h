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
    uint16_t material_flags; /* Initial flags only; live per-texture flags use material_get. */
} MessiahModelView;
/* Assemble4677c0 ->4679b0 -> optional467da0 ->cached4688d0 ->468320.
 * Work budget applies separately to each bounded traversal. Cached options0x80
 * reuse is rejected; caller supplies explicit cache and8/16-bit depth.
 * -1 invalid/unsupported, -2 budget, -3 allocation. On failure *out unchanged.
 * Success returns a new owned model; caller must destroy it. No GPU upload. */
int messiah_model_create_cached(const void *dcr,size_t dcr_size,
    const void *cache,size_t cache_size,float scale,unsigned depth,unsigned flags,
    uint16_t material_flags,size_t budget,MessiahModel **out);
/* Header-referenced shared material path44238d/468960: exactly one child
 * part uses source texture descriptor0, full texture width/height, origin0,
 * texture0 and header-path source dimensions256x256. Copies source cache
 * storage so the source may be destroyed independently. Shares refcounted
 * mutable material flags with source texture0. Inherits material
 * flags/depth, sets option80, prepares child geometry/UVs normally. No CMP
 * dependency resolution, GPU handles or source resource loading is implied. */
int messiah_model_create_shared(const void *dcr,size_t dcr_size,
    const MessiahModel *source,float scale,unsigned flags,size_t budget,MessiahModel **out);
/* Script type51 updates part flags+20 in the loaded DCR resource. */
int messiah_model_part_chroma(const MessiahModel *model,uint32_t selector,uint32_t mask);
/* Mutable original material+6 state per texture. Shared children alias texture0
 * of the source, even after source destruction. This per-texture state is separate
 * from DCR part flags and is not thread safe. Getter
 * output unchanged on invalid index. No GPU update/upload is performed here. */
int messiah_model_material_get(const MessiahModel *model,size_t texture,uint16_t *flags);
int messiah_model_material_set(const MessiahModel *model,size_t texture,uint16_t flags);
const MessiahModelView *messiah_model_get(const MessiahModel *model);
void messiah_model_destroy(MessiahModel *model);
/* Original442350 derives loader material flags from actor header+104.
 * Original407b47..407f5c enables color key for material0x80 unless the
 * global override5bc0fc is nonzero. This is the normal draw branch; special
 * bump paths and other draw/blend state are separate. */
uint16_t messiah_model_material_flags_from_class(uint32_t header_class);
int messiah_model_color_key_enabled(uint16_t flags,int disabled);
#endif
