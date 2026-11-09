#include "messiah_camera.h"
#include "messiah_pose.h"
#include "messiah_collision.h"
#include <math.h>
#include <string.h>
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value) {
    if (!camera) return -1;
    camera->ground_clearance=value;
    camera->valid|=MESSIAH_CAMERA_GROUND_CLEARANCE;
    return 0;
}

int messiah_camera_pair(MessiahCameraState *camera,MessiahCameraControls *controls,
    uint8_t type,float distance,float angle) {
    if (!camera || !controls || (type!=15 && type!=16)) return -1;
    if (type==15) {
        camera->distance=distance;camera->angle=angle;camera->valid|=MESSIAH_CAMERA_PAIR;
        if (!controls->interpolate) {
            camera->current_distance=distance;camera->current_angle=angle;
            camera->valid|=MESSIAH_CAMERA_CURRENT_PAIR;
        }
        /* Original x87 unordered comparison sets ZF, following the zero path. */
        if (controls->override_enabled && controls->override_distance==controls->override_distance &&
            controls->override_distance!=0) controls->override_distance=distance;
    } else {
        camera->target_distance=distance;camera->target_angle=angle;camera->valid|=MESSIAH_CAMERA_TARGET_PAIR;
        if (!controls->interpolate) {
            camera->current_target_distance=distance;camera->current_target_angle=angle;
            camera->valid|=MESSIAH_CAMERA_CURRENT_TARGET_PAIR;
        }
    }
    return 0;
}


/* Original420040/4200d0 intermediates round only at vector stores. */
static void camera_normalize(float v[3]) {
    long double x=v[0],y=v[1],z=v[2],sum=(z*z+y*y)+x*x;
    if (sum==0) return;
    long double inverse=1.0L/sqrtl(sum);
    v[0]=(float)(x*inverse);v[1]=(float)(y*inverse);v[2]=(float)(z*inverse);
}
static void camera_cross(const float a[3],const float b[3],float out[3]) {
    out[0]=(float)((long double)b[2]*a[1]-(long double)a[2]*b[1]);
    out[1]=(float)((long double)a[2]*b[0]-(long double)b[2]*a[0]);
    out[2]=(float)((long double)b[1]*a[0]-(long double)a[1]*b[0]);
}
int messiah_camera_view(const float origin[3],const float target[3],
    const float up[3],float view[12]) {
    if (!origin || !target || !up || !view) return -1;
    float forward[3],side[3],vertical[3],rotation[12]={0};
    float translation[12]={1,0,0,0,1,0,0,0,1,0,0,0};
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(origin[i]) || !isfinite(target[i]) || !isfinite(up[i])) return -1;
        forward[i]=(float)((long double)target[i]-origin[i]);
        if (!isfinite(forward[i])) return -1;
        translation[9+i]=-origin[i];
    }
    camera_normalize(forward);
    camera_cross(forward,up,side);camera_normalize(side);
    camera_cross(forward,side,vertical);
    for (unsigned i=0;i<3;++i) {
        rotation[3*i]=side[i];rotation[3*i+1]=vertical[i];rotation[3*i+2]=forward[i];
    }
    return messiah_pose_compose(translation,rotation,view);
}

static long double camera_cosine(long double angle) {
#if defined(__i386__) || defined(__x86_64__)
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(angle));
    return result;
#else
    return cosl(angle);
#endif
}
int messiah_camera_planes(float angle_x,float angle_y,const float view[12],
    const float origin[3],float planes[5][4]) {
    if (!view || !origin || !planes || !isfinite(angle_x) || !isfinite(angle_y)) return -1;
    for (unsigned i=0;i<9;++i) if (!isfinite(view[i])) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(origin[i])) return -1;
    double x=(double)((long double)angle_x*2.0L*0x1.1df46a2529e84p-7);
    long double y=(long double)angle_y*2.0L*0x1.1df46a2529e84p-7;
    float cx=(float)camera_cosine(x),cy=(float)camera_cosine(y);
    float sx=(float)camera_cosine(0x1.921fb54442eeap+0-(long double)x);
    float sy=(float)camera_cosine(0x1.921fb54442eeap+0-(long double)(double)y);
    float local[4][3]={{cx,0,sx},{-cx,0,sx},{0,-cy,sy},{0,cy,sy}};
    float result[5][4];
    for (unsigned i=0;i<5;++i) {
        for (unsigned j=0;j<3;++j) {
            const float *r=view+3*j;
            result[i][j]=i==4?r[2]:(float)(((long double)local[i][2]*r[2]+
                (long double)r[1]*local[i][1])+(long double)r[0]*local[i][0]);
        }
        /* The world fifth plane passes through origin; local near offset -4
         * at camera18c is not applied by original481250. */
        result[i][3]=(float)((-(long double)result[i][0]*origin[0]-
            (long double)result[i][1]*origin[1])-(long double)result[i][2]*origin[2]);
        for (unsigned j=0;j<4;++j) if (!isfinite(result[i][j])) return -1;
    }
    memcpy(planes,result,sizeof result);return 0;
}

int messiah_camera_projection(float angle_y,int32_t width,int32_t height,
    MessiahCameraProjection *out) {
    if (!out || !isfinite(angle_y) || width<=0 || height<=0) return -1;
    long double radians=(90.0L-angle_y)*2.0L*0x1.1df46a2529e84p-7;
    if (fabsl(radians)>=0x1p63L) return -1; /* x87 fptan range; no pushed1 outside it. */
    long double tangent,angle;
#if defined(__i386__) || defined(__x86_64__)
    __asm__("fptan; fstp %%st(0)" : "=t"(tangent) : "0"(radians) : "st(1)");
#else
    tangent=tanl(radians);
#endif
    MessiahCameraProjection next;
    next.angle_y=angle_y;
    next.scale=(float)(tangent*0.5L*height);
    if (!isfinite(next.scale) || next.scale==0) return -1;
    long double ratio=(2.0L*next.scale)/(long double)width;
#if defined(__i386__) || defined(__x86_64__)
    __asm__("fpatan" : "=t"(angle) : "0"(1.0L),"u"(ratio) : "st(1)");
#else
    angle=atanl(ratio);
#endif
    next.angle_x=(float)(90.0L-angle*180.0L*0x1.45f306dc9c709p-2);
    next.inverse_scale=(float)(1.0L/next.scale);
    if (!isfinite(next.angle_x) || !isfinite(next.inverse_scale)) return -1;
    *out=next;return 0;
}

int messiah_camera_interpolate_properties(MessiahCameraState *camera,float speed) {
    const uint32_t required=MESSIAH_CAMERA_PAIR|MESSIAH_CAMERA_CURRENT_PAIR|
        MESSIAH_CAMERA_TARGET_PAIR|MESSIAH_CAMERA_CURRENT_TARGET_PAIR;
    if (!camera || (camera->valid&required)!=required) return -1;
    float divisor=(float)((long double)speed*8.0L);
    /* Original43ec40 treats unordered comparison like zero: leave untouched. */
    if (divisor==0 || isnan(divisor)) return 0;
    MessiahCameraState next=*camera;
    next.current_distance=(float)(((long double)camera->distance-camera->current_distance)/divisor+camera->current_distance);
    next.current_target_distance=(float)(((long double)camera->target_distance-camera->current_target_distance)/divisor+camera->current_target_distance);
    next.current_angle=(float)(((long double)camera->angle-camera->current_angle)/divisor+camera->current_angle);
    next.current_target_angle=(float)(((long double)camera->target_angle-camera->current_target_angle)/divisor+camera->current_target_angle);
    *camera=next;return 0;
}

int messiah_camera_motion_step(MessiahCameraMotion *motion,
    const float desired_position[3],const float desired_target[3],
    const float reference_position[3],const MessiahCameraMotionControls *controls,
    uint8_t *snapped) {
    if (!motion || !desired_position || !desired_target || !reference_position || !controls || !snapped) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(motion->position[i]) || !isfinite(motion->target[i]) ||
            !isfinite(desired_position[i]) || !isfinite(desired_target[i]) ||
            !isfinite(reference_position[i])) return -1;
    }
    if (!isfinite(controls->threshold_scale) || !isfinite(controls->threshold_time)) return -1;
    uint8_t snap=!controls->interpolate || controls->fixed_source ||
        (controls->special_mode && (controls->special_flags&1));
    MessiahCameraMotion next=*motion;
    if (snap) {
        memcpy(next.position,desired_position,sizeof next.position);
        memcpy(next.target,desired_target,sizeof next.target);
    } else {
        float divisor=6.0f;
        if (!controls->fixed_smoothing) {
            long double dx=(long double)motion->position[0]-reference_position[0];
            long double dy=(long double)motion->position[1]-reference_position[1];
            long double dz=(long double)motion->position[2]-reference_position[2];
            long double distance=(dz*dz+dy*dy)+dx*dx;
            if (distance!=0) distance=sqrtl(distance);
            double coefficient=13.0;
            if (distance>(long double)controls->threshold_scale*controls->threshold_time) {
                dx=(long double)motion->position[0]-desired_position[0];
                dy=(long double)motion->position[1]-desired_position[1];
                dz=(long double)motion->position[2]-desired_position[2];
                long double value=13.0L-((dz*dz+dy*dy)+dx*dx)*(float)0.00033333332976326346;
                coefficient=(double)value;
                if (5.0L>value) coefficient=5.0;
            }
            if (controls->actor_present) {
                if (!(controls->actor_flags&0x20000)) coefficient=13.0;
                else if (coefficient>9.0) coefficient=9.0;
            }
            divisor=(float)coefficient;
        }
        /* Original43ec70 uses one extended reciprocal, not direct division. */
        long double reciprocal=1.0L/divisor;
        for (unsigned i=0;i<3;++i) {
            next.position[i]=(float)(((long double)desired_position[i]-motion->position[i])*reciprocal+motion->position[i]);
            next.target[i]=(float)(((long double)desired_target[i]-motion->target[i])*reciprocal+motion->target[i]);
        }
    }
    *motion=next;*snapped=snap;return 0;
}

int messiah_camera_clearance(const float desired[3],float clearance,uint8_t skip_zero,
    MessiahCameraRay ray,void *context,float corrected[3],uint32_t *flags) {
    if (!desired || !corrected || !flags || !isfinite(clearance)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(desired[i])) return -1;
    float result[3];memcpy(result,desired,sizeof result);uint32_t bits=0;
    if (!(skip_zero && clearance==0)) {
        if (!ray) return -1;
        float end[3],response[3];memcpy(end,desired,sizeof end);
        end[1]=(float)((long double)desired[1]-clearance);
        if (!isfinite(end[1])) return -1;
        int status=ray(context,desired,end,response,&bits);if (status) return status;
        for (unsigned i=0;i<3;++i) if (!isfinite(response[i])) return -1;
        if (bits) {
            memcpy(end,response,sizeof end);
            end[1]=(float)((long double)response[1]+clearance);
            if (!isfinite(end[1])) return -1;
            status=ray(context,response,end,result,&bits);if (status) return status;
            for (unsigned i=0;i<3;++i) if (!isfinite(result[i])) return -1;
            result[1]=(float)((long double)result[1]-5.0L);
            if (!isfinite(result[1])) return -1;
        }
    }
    memcpy(corrected,result,sizeof result);*flags=bits;return 0;
}

int messiah_camera_obstacle_clearance(const float desired[3],const float reference[3],
    const float offset[3],const float current_target[3],float clearance,uint8_t skip_zero,
    MessiahCameraObstacleSweep sweep,MessiahCameraRay ray,void *context,
    float corrected[3],float adjusted_target[3],uint32_t *flags) {
    if (!desired || !reference || !offset || !current_target || !sweep ||
        !corrected || !adjusted_target || !flags || !isfinite(clearance)) return -1;
    float start[3],end[3],target[3],result[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(desired[i]) || !isfinite(reference[i]) || !isfinite(offset[i]) || !isfinite(current_target[i])) return -1;
        start[i]=reference[i];end[i]=(float)((long double)desired[i]+offset[i]);
        target[i]=current_target[i];if (!isfinite(end[i])) return -1;
    }
    start[1]=(float)(((long double)reference[1]-50.0L)-5.0L);
    if (!isfinite(start[1])) return -1;
    MessiahCameraObstacleContact contact;
    int status=sweep(context,start,end,&contact);if (status) return status;
    if (!isfinite(contact.fraction) || !isfinite(contact.scale)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(contact.position[i]) || !isfinite(contact.direction[i])) return -1;
    if (contact.fraction<0.25f) {
        long double amount=(0.25L-contact.fraction)*contact.scale;
        for (unsigned i=0;i<3;++i) {
            target[i]=(float)((long double)target[i]-(long double)contact.direction[i]*amount);
            if (!isfinite(target[i])) return -1;
        }
    }
    uint32_t ray_flags;
    status=messiah_camera_clearance(contact.position,clearance,skip_zero,ray,context,result,&ray_flags);
    if (status) return status;
    memcpy(corrected,result,sizeof result);memcpy(adjusted_target,target,sizeof target);
    *flags=contact.flags|ray_flags;return 0;
}

int messiah_camera_actor_follow(const float position[3],const float orientation[12],
    uint16_t height,const float euler[3],const MessiahCameraState *properties,
    MessiahCameraFollow *out) {
    if (!position || !orientation || !euler || !properties || !out) return -1;
    unsigned required=MESSIAH_CAMERA_CURRENT_PAIR|MESSIAH_CAMERA_CURRENT_TARGET_PAIR;
    if ((properties->valid&required)!=required) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    for (unsigned i=0;i<9;++i) if (!isfinite(orientation[i])) return -1;
    float rotation[12],combined[12]={0},offset[3];
    if (messiah_collision_rotation(euler,rotation)) return -1;
    /* 420220(orientation,rotation): row products, reverse summation order. */
    for (unsigned r=0;r<3;++r) for (unsigned c=0;c<3;++c) {
        combined[r*3+c]=(float)(((long double)orientation[r*3+2]*rotation[6+c]+
            (long double)orientation[r*3+1]*rotation[3+c])+
            (long double)orientation[r*3]*rotation[c]);
        if (!isfinite(combined[r*3+c])) return -1;
    }
    MessiahCameraFollow next;
    float local[3]={0,properties->current_angle,properties->current_distance};
    if (messiah_collision_transform(local,combined,0,offset)) return -1;
    for (unsigned i=0;i<3;++i) {
        next.reference[i]=position[i];
        next.position[i]=(float)((long double)position[i]+offset[i]);
    }
    next.reference[1]=(float)((long double)position[1]+50.0L);
    local[1]=properties->current_target_angle;local[2]=properties->current_target_distance;
    if (messiah_collision_transform(local,combined,0,offset)) return -1;
    for (unsigned i=0;i<3;++i) {
        next.target[i]=(float)((long double)position[i]+offset[i]);
        if (!isfinite(next.reference[i]) || !isfinite(next.position[i]) ||
            !isfinite(next.target[i])) return -1;
    }
    next.ground_clearance=(float)((long double)height+properties->current_angle);
    if (!isfinite(next.ground_clearance)) return -1;
    *out=next;return 0;
}

int messiah_camera_orbit(const float actor_position[3],uint32_t player_flags,
    float response,uint8_t bypass,MessiahCameraOrbit *orbit,float desired_position[3]) {
    if (!orbit || !desired_position) return -1;
    if (bypass) return 0;
    for (unsigned i=0;i<3;++i) if (!isfinite(orbit->angles[i])) return -1;
    if (orbit->angles[0]==0 && orbit->angles[1]==0 && orbit->angles[2]==0) return 0;
    if (!actor_position) return -1;
    MessiahCameraOrbit next=*orbit;
    long double factor;
    if (player_flags&0x20000) factor=(float)0.63f;
    else {
        if (!isfinite(response)) return -1;
        factor=0.93f-((10.0L-response)*0.1f)*0.3f;
        next.factor=(float)factor;
        if (!isfinite(next.factor)) return -1;
    }
    for (unsigned i=0;i<3;++i) {
        next.angles[i]=(float)((long double)orbit->angles[i]*factor);
        if (!isfinite(next.angles[i]) || !isfinite(actor_position[i]) ||
            !isfinite(desired_position[i])) return -1;
    }
    if (next.angles[1]>1024) next.angles[1]=1024;
    if (next.angles[1]<-1024) next.angles[1]=-1024;
    float matrix[12],relative[3],rotated[3];
    if (messiah_collision_rotation(next.angles,matrix)) return -1;
    for (unsigned i=0;i<3;++i) relative[i]=(float)((long double)desired_position[i]-actor_position[i]);
    if (messiah_collision_transform(relative,matrix,0,rotated)) return -1;
    for (unsigned i=0;i<3;++i) {
        rotated[i]=(float)((long double)rotated[i]+actor_position[i]);
        if (!isfinite(rotated[i])) return -1;
    }
    *orbit=next;memcpy(desired_position,rotated,sizeof rotated);return 0;
}

int messiah_camera_actor_linked(const float position[3],const float linked_matrix[12],
    MessiahCameraFollow *state) {
    if (!position || !linked_matrix || !state) return -1;
    MessiahCameraFollow next=*state;const float local[3]={-400,500,-500};
    if (messiah_collision_transform(local,linked_matrix,1,next.position)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(position[i])) return -1;
        next.target[i]=position[i];
    }
    next.target[1]=(float)((long double)position[1]+200);
    if (!isfinite(next.target[1])) return -1;
    *state=next;return 0;
}

int messiah_camera_fixed_source(const float offset[3],const float source[12],
    MessiahCameraFollow *out) {
    if (!offset || !source || !out) return -1;
    MessiahCameraFollow next={0};float target[3]={offset[0],offset[1],(float)((long double)offset[2]+500)};
    if (messiah_collision_transform(offset,source,1,next.position) ||
        messiah_collision_transform(target,source,1,next.target)) return -1;
    memcpy(next.reference,next.position,sizeof next.reference);*out=next;return 0;
}

int messiah_camera_detached_source(const float reference[3],float actor_y,float attached_y,
    const float euler[3],float yaw,MessiahCameraFollow *out,float *desired_angle) {
    if (!reference || !euler || !out || !desired_angle || !isfinite(actor_y) ||
        !isfinite(attached_y) || !isfinite(yaw) || fabsl((long double)yaw)>=0x1p63L) return -1;
    long double sine;
#if defined(__i386__) || defined(__x86_64__)
    __asm__("fsin" : "=t"(sine) : "0"((long double)yaw));
#else
    sine=sinl((long double)yaw);
#endif
    double stored_sine=(double)sine;float y[12]={0},rotation[12],combined[12]={0};
    y[0]=y[8]=(float)camera_cosine(yaw);y[2]=(float)-stored_sine;y[6]=(float)stored_sine;y[4]=1;
    if (messiah_collision_rotation(euler,rotation)) return -1;
    for (unsigned r=0;r<3;++r) for (unsigned c=0;c<3;++c)
        combined[r*3+c]=(float)(((long double)rotation[r*3+2]*y[6+c]+
            (long double)rotation[r*3+1]*y[3+c])+(long double)rotation[r*3]*y[c]);
    const float local[3]={0,0,-100};float offset[3];
    if (messiah_collision_transform(local,combined,0,offset)) return -1;
    camera_normalize(offset);
    for (unsigned i=0;i<3;++i) offset[i]=(float)((long double)offset[i]*100);
    float angle=(float)((long double)attached_y-actor_y);
    if (!isfinite(angle)) return -1;
    MessiahCameraFollow next={0};
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(reference[i])) return -1;
        next.reference[i]=reference[i];
        next.target[i]=(float)((i==1?(long double)angle+reference[i]:(long double)reference[i])+offset[i]);
        next.position[i]=(float)((long double)next.target[i]-offset[i]);
        if (!isfinite(next.target[i]) || !isfinite(next.position[i])) return -1;
    }
    *out=next;*desired_angle=angle;return 0;
}

int messiah_camera_locked_source(const float position[3],const float euler[3],float yaw,
    MessiahCameraFollow *out,float *desired_angle) {
    return messiah_camera_detached_source(position,0,10,euler,yaw,out,desired_angle);
}

static long double camera_path_ease(float time,float ease_out,float ease_in) {
    long double t=time,a=ease_out,b=ease_in,sum=a+b;
    if (t==0 || t==1 || sum==0) return t;
    if (sum>1) {long double inverse=1/sum;a*=inverse;b*=inverse;}
    long double k=1/((2-a)-b);
    if (t<a) return ((k/a)*t)*t;
    if (t<1-b) return (2*t-a)*k;
    long double remaining=1-t;
    return 1-((k/b)*remaining)*remaining;
}
int messiah_camera_path_sample(const MessiahCameraKey *keys,size_t count,float time,float out[3]) {
    if (!keys || !count || count>INT32_MAX || !out) return -1;
    size_t selected=count-1;
    if (count>1) {
        if (!isfinite(time)) return -1;
        for (size_t i=0;i+1<count;++i)
            if ((long double)keys[i].time<=time && (long double)keys[i+1].time>time) {selected=i;break;}
    }
    const MessiahCameraKey *a=keys+selected;float next[3];
    if (selected==count-1 || (long double)a->time==time) memcpy(next,a->position,sizeof next);
    else {
        const MessiahCameraKey *b=a+1;
        uint32_t bits=(uint32_t)b->time-(uint32_t)a->time;
        int64_t denominator=bits<0x80000000u?bits:(int64_t)bits-4294967296LL;
        if (!denominator || !isfinite(a->ease_out) || !isfinite(b->ease_in)) return -1;
        float t=(float)(((long double)time-a->time)/denominator);
        t=(float)camera_path_ease(t,a->ease_out,b->ease_in);
        if (!isfinite(t)) return -1;
        long double square=(long double)t*t,cube=square*t,common=2*cube-3*square;
        float weights[4]={(float)(common+1),(float)-common,
            (float)((cube-2*square)+t),(float)(cube-square)};
        for (unsigned i=0;i<3;++i)
            next[i]=(float)((((long double)a->outgoing[i]*weights[2]+(long double)b->position[i]*weights[1])+
                (long double)b->incoming[i]*weights[3])+(long double)a->position[i]*weights[0]);
    }
    for (unsigned i=0;i<3;++i) if (!isfinite(next[i])) return -1;
    memcpy(out,next,sizeof next);return 0;
}

int messiah_camera_timeline_step(MessiahCameraTimeline *timeline,const MessiahCameraTracks *tracks,
    MessiahCameraMotion *current,MessiahCameraMotion *desired) {
    if (!timeline || !current || !desired) return -1;
    if (!timeline->active) return 0;
    if (!tracks) {timeline->active=0;return 0;}
    if (!isfinite(timeline->time) || !isfinite(timeline->end) || !isfinite(timeline->step)) return -1;
    MessiahCameraTimeline next=*timeline;MessiahCameraMotion motion=*current,target;
    if (next.time>next.end) {
        next.active=0;
        if (!(next.flags&2)) motion=next.saved;
    }
    if (tracks->position_count) {
        if (messiah_camera_path_sample(tracks->position_keys,tracks->position_count,next.time,target.position)) return -1;
    } else memcpy(target.position,tracks->fixed.position,sizeof target.position);
    if (tracks->target_count) {
        if (messiah_camera_path_sample(tracks->target_keys,tracks->target_count,next.time,target.target)) return -1;
    } else memcpy(target.target,tracks->fixed.target,sizeof target.target);
    if (next.flags&1) motion=target;
    for (unsigned i=0;i<3;++i) if (!isfinite(target.position[i]) || !isfinite(target.target[i]) ||
        !isfinite(motion.position[i]) || !isfinite(motion.target[i])) return -1;
    next.previous_time=next.time;next.time=(float)((long double)next.step+next.time);
    if (!isfinite(next.time)) return -1;
    *timeline=next;*current=motion;*desired=target;return 0;
}

int messiah_camera_timeline_begin(const float position_bounds[2],const float target_bounds[2],
    const MessiahCameraMotion *main_camera,MessiahCameraTimeline *timeline) {
    if (!position_bounds || !target_bounds || !main_camera || !timeline) return -1;
    for (unsigned i=0;i<2;++i) if (!isfinite(position_bounds[i]) || !isfinite(target_bounds[i])) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(main_camera->position[i]) || !isfinite(main_camera->target[i])) return -1;
    float start=position_bounds[0],end=position_bounds[1];
    if (start>target_bounds[0]) start=target_bounds[0];
    if (target_bounds[1]>end) end=target_bounds[1];
    MessiahCameraTimeline next={.time=start,.previous_time=start,.end=end,.step=1,.flags=0,.active=1,.saved=*main_camera};
    *timeline=next;return 0;
}

int messiah_camera_timeline_control(MessiahCameraTimeline *timeline,
    int32_t selector,int32_t mode,uint32_t value) {
    if (!timeline) return -1;
    if (selector==1) switch (mode) {
        case 8: timeline->flags=value;break;
        case 0x24: timeline->flags|=value;break;
        case 0x26: timeline->flags&=~value;break;
        case 0x23: timeline->flags&=value;break;
        default: break;
    }
    else if (selector==2) timeline->step=(float)((long double)mode*0x1.0624dep-10L);
    return 0;
}

int messiah_camera_mode_previous(MessiahCameraModeState *state,
    const MessiahCameraModeControls *controls,int32_t request,uint8_t *sound6) {
    if (!state || !controls || !sound6) return -1;
    MessiahCameraModeState next=*state;uint8_t sound=0;next.request=request;
    if (!controls->fixed_smoothing && !controls->hold && !controls->special &&
        !controls->alternative && (!controls->gate5d25e0 || next.mode>0) &&
        next.mode>=0 && controls->player_present) {
        if (!next.mode) {
            memset(next.euler,0,sizeof next.euler);next.selection=-1;
            next.desired_angle=controls->restore_angle;next.field1c4=controls->restore_field1c4;
        }
        --next.mode;
        if (next.mode<0) {next.mode=-1;next.fixed_source=0;}
        sound=controls->player_category!=8 && controls->audio_available;
    }
    if (next.mode<0) next.request=-1;
    *state=next;*sound6=sound;return 0;
}

int messiah_camera_align_player(const float matrix[12],float euler[3],float *yaw) {
    if (!matrix || !euler || !yaw || !isfinite(matrix[0]) ||
        !isfinite(matrix[6]) || !isfinite(matrix[8])) return -1;
    long double sine=matrix[6],cosine;
    if (fabsl(sine)>=1) {
        sine=sine<0?-1:1;cosine=sqrtl((1+sine)*(1-sine));
    } else {
        double stored=(double)sqrtl(1-sine*sine);
        if (matrix[0]<0 && matrix[8]<0) stored=-stored;
        cosine=stored;
    }
    long double angle;
#if defined(__i386__) || defined(__x86_64__)
    __asm__("fpatan" : "=t"(angle) : "0"(cosine),"u"(sine) : "st(1)");
#else
    angle=atan2l(sine,cosine);
#endif
    float middle=(float)angle;
    float next[3]={0,(float)((long double)middle*651.89862060546875L),0};
    if (!isfinite(next[1])) return -1;
    memcpy(euler,next,sizeof next);*yaw=0;return 0;
}

int messiah_camera_ground_source(const MessiahCameraGroundSource *source,
    MessiahCameraGroundRay ray,void *context,MessiahCameraFollow *out,float *desired_angle) {
    if (!source || !ray || !out || !desired_angle) return -1;
    float start[3],end[3],normal[3]={0};uint32_t flags=0;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(source->camera_position[i]) || !isfinite(source->player_reference[i]) ||
            !isfinite(source->reference[i])) return -1;
        start[i]=end[i]=source->camera_position[i];
    }
    start[1]=(float)((long double)start[1]+50);end[1]=(float)((long double)end[1]-50);
    if (!isfinite(start[1]) || !isfinite(end[1])) return -1;
    int rc=ray(context,start,end,&flags,normal);if (rc) return rc;
    if (!flags) {
        if (!isfinite(source->player_height)) return -1;
        for (unsigned i=0;i<3;++i) {
            if (!isfinite(source->player_position[i])) return -1;
            start[i]=end[i]=source->player_position[i];
        }
        start[1]=(float)((long double)source->player_height+start[1]);
        end[1]=(float)((long double)start[1]-100);
        if (!isfinite(start[1]) || !isfinite(end[1])) return -1;
        rc=ray(context,start,end,&flags,normal);if (rc) return rc;
    }
    float matrix[12]={0};
    if (flags) {
        for (unsigned i=0;i<3;++i) {
            if (!isfinite(normal[i]) || !isfinite(source->orientation[6+i])) return -1;
            matrix[3+i]=normal[0]; /* Original copies5b1994 into all three slots. */
        }
        camera_cross(source->orientation+6,normal,matrix);
        camera_cross(normal,matrix,matrix+6);
    } else memcpy(matrix,source->orientation,9*sizeof(float));
    const float local[3]={0,0,1};float direction[3];
    if (messiah_collision_transform(local,matrix,1,direction)) return -1;
    MessiahCameraFollow next={0};
    for (unsigned i=0;i<3;++i) {
        next.reference[i]=source->reference[i];next.position[i]=source->player_reference[i];
        next.target[i]=(float)((long double)next.position[i]-10*(long double)direction[i]);
        if (!isfinite(next.target[i])) return -1;
    }
    *out=next;*desired_angle=20;return 0;
}

int messiah_camera_position_override(float desired[3],uint8_t diagnostic,
    uint8_t primary_enabled,const float primary[3],
    uint8_t secondary_enabled,const float secondary[3]) {
    if (!desired) return -1;
    if (diagnostic || (!primary_enabled && !secondary_enabled)) return 0;
    const float *chosen=secondary_enabled?secondary:primary;
    if (!chosen) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(chosen[i])) return -1;
    memmove(desired,chosen,3*sizeof(float));return 0;
}

int messiah_camera_position_lock_toggle(MessiahCameraPositionLock *lock,
    uint8_t debug_enabled,uint8_t *request,const float current[3]) {
    if (!lock || !request) return -1;
    if (!debug_enabled || !*request) return 0;
    MessiahCameraPositionLock next=*lock;
    if (next.enabled) next.enabled=0;
    else {
        if (!current) return -1;
        for (unsigned i=0;i<3;++i) if (!isfinite(current[i])) return -1;
        memcpy(next.position,current,sizeof next.position);next.enabled=1;
    }
    *lock=next;*request=0;return 0;
}
