#include "messiah_collision.h"
#include <float.h>
#include <math.h>

int messiah_collision_ground_sweep(const float base[3],const float offset[3],
    uint16_t feet_radius,MessiahCollisionGroundSweep *out) {
    MessiahCollisionGroundSweep next;
    if (!base || !offset || !out) return -1;
    for (unsigned i=0;i<3;++i) {
        long double value;
        if (!isfinite(base[i]) || !isfinite(offset[i])) return -1;
        value=(long double)base[i]+((long double)offset[i]-0.0L);
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        next.start[i]=next.end[i]=(float)value;
    }
    next.end[1]=(float)((long double)next.start[1]-20.0L);
    next.radius=(float)feet_radius;
    *out=next;
    return 0;
}
int messiah_collision_material_allows(uint16_t properties,int32_t query_kind,uint8_t mode) {
    return !(properties&2) || query_kind!=0 || mode!=0;
}
int messiah_collision_query(const MessiahCollisionState *state,int16_t query,
                             int32_t mask,int32_t *value) {
    if (!state || !value) return -1;
    if (query==18 && (state->valid&MESSIAH_COLLISION_ANGLE)) *value=state->angle;
    else if (query==44 && (state->valid&MESSIAH_COLLISION_FACE)) *value=state->face_angle;
    else if (query==26 && (state->valid&MESSIAH_COLLISION_MATERIAL)) {
        uint32_t bits=state->material_flags&(uint32_t)mask;
        *value=(int32_t)(bits<UINT32_C(0x80000000)?(int64_t)bits:(int64_t)bits-INT64_C(4294967296));
    } else return -1;
    return 0;
}
