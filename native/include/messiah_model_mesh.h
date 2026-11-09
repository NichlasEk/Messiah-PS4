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
 * Shared-part seam overrides, LOD, normals, lighting and GPU upload remain
 * separate; this function does not claim complete original renderer behavior.
 * memory_limit bounds all live allocation requests including temporary data.
 * Return0/-1, *out unchanged on failure. Destroy successful result explicitly.
 * Model and poses may be released after construction. */
int messiah_model_mesh_create(const MessiahModel *model,const float *poses,
    size_t pose_count,int weighted,size_t memory_limit,MessiahModelMesh **out);
void messiah_model_mesh_destroy(MessiahModelMesh *mesh);
#endif
