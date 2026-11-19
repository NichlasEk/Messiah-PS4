#ifndef MESSIAH_MODEL_MESH_H
#define MESSIAH_MODEL_MESH_H
#include "messiah_dcr_model.h"
#include "messiah_skin.h"
typedef struct {uint32_t index[3],part;} MessiahModelTriangle;
typedef struct {
    MessiahSkinPoint *points; /* UV in cache pixel coordinates, not normalized. */
    MessiahModelTriangle *triangles;
    size_t point_count,triangle_count;
} MessiahModelMesh;
/* Assemble a full-detail posed mesh from an owned model. Pose matrices are
 * world-space12-float records. Cyclic rows include duplicate closing points
 * with groupheader+2 U, and optional end fans (part+20 bits1/2). Explicit
 * triangle parts use their index tables. Packed join winding is converted to
 * the explicit triangle callback order (0,2,1). Part indexes identify material.
 * Full-selected shared seams include owner endpoint overrides and closing UV.
 * LOD, normals, lighting and GPU upload remain separate; this function does
 * not claim complete original renderer behavior.
 * memory_limit bounds all live allocation requests including temporary data.
 * Zero-node rigid models take NULL poses and return local coordinates.
 * Return0/-1, *out unchanged on failure. Destroy successful result explicitly.
 * Model and poses may be released after construction. */
int messiah_model_mesh_create(const MessiahModel *model,const float *poses,
    size_t pose_count,int weighted,size_t memory_limit,MessiahModelMesh **out);
void messiah_model_mesh_destroy(MessiahModelMesh *mesh);
typedef struct {
    uint16_t part,group,record;
    uint8_t u,v;
    size_t record_offset;
} MessiahModelSeamReference;
/* Resolve one prepared8B seam-table entry to its10B geometry record.
 * The original46c6b0 resolves these references before creating seam vertices.
 * group_override=-1 uses the stored group; a nonnegative value overrides only
 * references to owner_part, as the runtime endpoint-selection branch does.
 * UV here is the seam-table UV, separate from the referenced record UV.
 * Return0/-1; *out unchanged on failure. Does not generate seam triangles. */
int messiah_model_seam_reference(const MessiahModel *model,size_t owner_part,
    size_t entry,int group_override,MessiahModelSeamReference *out);
#endif
