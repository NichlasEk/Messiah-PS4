#ifndef MESSIAH_SKIN_H
#define MESSIAH_SKIN_H
#include "messiah_dcr.h"
typedef struct {float position[3],uv[2];} MessiahSkinPoint;
/* Original46a820 (weighted) /46a8e0 (unweighted) record deformation.
 * Prepared10B geometry record: three signed16 vertex references, byte UV.
 * Weighted path accumulates up to3 transformed positions in record order;
 * optional references -1 skipped, weights neither clamped nor normalized.
 * Unweighted path uses only first reference and ignores its weight.
 * Matrices are consecutive12-float poses. Normals/shading not evaluated.
 * Return0/-1, output unchanged on failure, output must not overlap inputs. */
int messiah_skin_record(const void *record,size_t record_size,
    const MessiahDcrVertex *vertices,size_t vertex_count,
    const float *poses,size_t pose_count,int weighted,MessiahSkinPoint *out);
#endif
