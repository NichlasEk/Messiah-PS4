#include "messiah_collision.h"
#include <float.h>
#include <math.h>

int messiah_collision_move_prepared(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context,MessiahCollisionMotion *motion,
    const MessiahCollisionDirection *initial) {
    MessiahCollisionMotion next_motion;
    MessiahCollisionMove result;
    long double squared,length;
    if (!state || !query || !iterations || iterations>INT32_MAX ||
        !isfinite(state->sweep.radius) || state->sweep.radius<0 ||
        !isfinite(state->sweep.lower)) return -1;
    if (motion) {
        next_motion=*motion;
        if (!isfinite(motion->scale)) return -1;
        for (unsigned i=0;i<3;++i) {
            if (!isfinite(motion->direction[i])) return -1;
            next_motion.projected[i]=0;
        }
    }
    result=*state;
    result.queries=result.contacts=result.material_flags=0;
    result.face.special_object=0;
    result.association.material=result.association.object=result.association.owner=0;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(result.sweep.start[i]) || !isfinite(result.sweep.end[i])) return -1;
    if (initial) {
        if (!isfinite(initial->scale) || initial->scale<0) return -1;
        result.sweep.scale=initial->scale;
        for (unsigned i=0;i<3;++i) {
            if (!isfinite(initial->direction[i])) return -1;
            result.sweep.direction[i]=initial->direction[i];
        }
    } else {
        for (unsigned i=0;i<3;++i) {
            long double delta=(long double)result.sweep.end[i]-result.sweep.start[i];
            if (!isfinite(delta) || fabsl(delta)>FLT_MAX) return -1;
            result.sweep.direction[i]=(float)delta;
        }
        squared=(long double)result.sweep.direction[2]*result.sweep.direction[2]+
            (long double)result.sweep.direction[1]*result.sweep.direction[1];
        squared+=(long double)result.sweep.direction[0]*result.sweep.direction[0];
        length=sqrtl(squared);
        if (length>FLT_MAX) return -1;
        result.sweep.scale=(float)length;
        if (squared!=0)
            for (unsigned i=0;i<3;++i)
                result.sweep.direction[i]=(float)((long double)result.sweep.direction[i]*(1.0L/length));
    }
    if (result.sweep.scale==0) {
        for (unsigned i=0;i<3;++i) result.position[i]=result.sweep.start[i];
        *state=result;return 0;
    }
    for (unsigned left=iterations;left;--left) {
        float center[3],radius;
        uint32_t material_flags=0;
        int hit,status;
        if (messiah_collision_motion_sphere(result.sweep.start,result.sweep.direction,
            result.sweep.scale,result.sweep.radius,center,&radius)) return -1;
        result.sweep.upper=1;
        result.association.material=0;
        hit=query(context,center,radius,&result.sweep,&result.face,&result.association,&material_flags);
        if (hit<0) return hit;
        if (hit>1 || !isfinite(result.sweep.upper) || result.sweep.upper<0 || result.sweep.upper>1) return -1;
        ++result.queries;
        if (hit) result.material_flags|=material_flags;
        if (result.sweep.upper!=1) {
            status=messiah_collision_response_motion(&result.sweep,left,&result.flags,motion?&next_motion:0);
            if (status<0) return status;
            ++result.contacts;
        }
        /* Original exhaustion restores adjusted start when initial limit>1,
           even if the last query missed; an earlier miss returns its target. */
        if (left==1 && iterations!=1) {
            for (unsigned i=0;i<3;++i) result.sweep.end[i]=result.sweep.start[i];
            break;
        }
        if (result.sweep.upper==1 || left==1) break;
    }
    for (unsigned i=0;i<3;++i) result.position[i]=result.sweep.end[i];
    *state=result;
    if (motion) *motion=next_motion;
    return 0;
}

int messiah_collision_move(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context) {
    return messiah_collision_move_motion(state,iterations,query,context,0);
}

int messiah_collision_move_motion(MessiahCollisionMove *state,unsigned iterations,
    MessiahCollisionMoveQuery query,void *context,MessiahCollisionMotion *motion) {
    return messiah_collision_move_prepared(state,iterations,query,context,motion,0);
}
