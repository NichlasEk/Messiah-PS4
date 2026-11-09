#include "messiah_pose.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#ifdef __FAST_MATH__
#error "Pose math requires ordered extended-precision operations"
#endif
int messiah_pose_quaternion(const float q[4],float matrix[12]) {
    if (!q || !matrix) return -1;
    for (unsigned i=0;i<4;++i) if (!isfinite(q[i])) return -1;
    long double x=q[0],y=q[1],z=q[2],w=q[3];
    long double norm=((w*w+z*z)+x*x)+y*y;
    if (!norm) return -1;
    long double scale=2.0L/norm,ys=y*scale,zs=z*scale,xs=x*scale;
    long double yy=y*ys,zz=z*zs,xx=x*xs;
    long double xy=ys*x,zw=zs*w,xz=x*zs,yw=w*ys,yz=y*zs;
    /* Original explicitly spills this one product to64-bit before reuse. */
    double xw=(double)(w*xs);
    float next[12]={
        (float)(1.0L-(zz+yy)),(float)(xy-zw),(float)(yw+xz),
        (float)(xy+zw),(float)(1.0L-(zz+xx)),(float)(yz-xw),
        (float)(xz-yw),(float)(xw+yz),(float)(1.0L-(yy+xx)),0,0,0};
    for (unsigned i=0;i<12;++i) if (!isfinite(next[i])) return -1;
    memcpy(matrix,next,sizeof next);return 0;
}
int messiah_pose_compose(const float local[12],const float parent[12],float out[12]) {
    if (!local || !parent || !out) return -1;
    for (unsigned i=0;i<12;++i) if (!isfinite(local[i]) || !isfinite(parent[i])) return -1;
    float next[12];
    for (unsigned row=0;row<4;++row) for (unsigned col=0;col<3;++col) {
        long double value=(long double)local[row*3+2]*parent[6+col];
        value+=(long double)local[row*3+1]*parent[3+col];
        value+=(long double)local[row*3]*parent[col];
        if (row==3) value+=parent[9+col];
        next[row*3+col]=(float)value;
        if (!isfinite(next[row*3+col])) return -1;
    }
    memcpy(out,next,sizeof next);return 0;
}

int messiah_pose_collision_prepare(const float previous[3],const float current[3],
    const float offset[3],const float previous_orientation[12],
    const float current_orientation[12],MessiahPoseCollisionFrame *out) {
    if (!previous || !current || !offset || !previous_orientation || !current_orientation || !out) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(previous[i]) || !isfinite(current[i]) || !isfinite(offset[i])) return -1;
    for (unsigned i=0;i<9;++i)
        if (!isfinite(previous_orientation[i]) || !isfinite(current_orientation[i])) return -1;
    MessiahPoseCollisionFrame next;
    for (unsigned i=0;i<3;++i) {
        next.previous_offset[i]=(float)(((long double)offset[2]*previous_orientation[6+i]+
            (long double)offset[1]*previous_orientation[3+i])+(long double)offset[0]*previous_orientation[i]);
        next.current_offset[i]=(float)(((long double)offset[2]*current_orientation[6+i]+
            (long double)offset[1]*current_orientation[3+i])+(long double)offset[0]*current_orientation[i]);
        next.start[i]=(float)((long double)previous[i]+next.previous_offset[i]);
        next.end[i]=(float)((long double)current[i]+next.current_offset[i]);
        if (!isfinite(next.previous_offset[i]) || !isfinite(next.current_offset[i]) ||
            !isfinite(next.start[i]) || !isfinite(next.end[i])) return -1;
    }
    *out=next;return 0;
}
int messiah_pose_collision_finish(const MessiahPoseCollisionFrame *frame,
    const float response[3],MessiahPoseCollisionFrame *out) {
    if (!frame || !response || !out) return -1;
    MessiahPoseCollisionFrame next=*frame;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(frame->start[i]) || !isfinite(response[i]) ||
            !isfinite(frame->previous_offset[i]) || !isfinite(frame->current_offset[i])) return -1;
        next.start[i]=(float)((long double)frame->start[i]-frame->previous_offset[i]);
        next.end[i]=(float)((long double)response[i]-frame->current_offset[i]);
        if (!isfinite(next.start[i]) || !isfinite(next.end[i])) return -1;
    }
    *out=next;return 0;
}

static long double pose_sin(long double value) {
#if defined(__i386__) || defined(__x86_64__)
    long double out;__asm__("fsin" : "=t"(out) : "0"(value));return out;
#else
    return sinl(value);
#endif
}
static long double pose_atan(long double y,long double x) {
#if defined(__i386__) || defined(__x86_64__)
    long double out;__asm__("fpatan" : "=t"(out) : "0"(x),"u"(y) : "st(1)");return out;
#else
    return atan2l(y,x);
#endif
}
int messiah_pose_interpolate(const float a[4],const float b[4],float fraction,float out[4]) {
    if (!a || !b || !out || !isfinite(fraction)) return -1;
    for (unsigned i=0;i<4;++i) if (!isfinite(a[i]) || !isfinite(b[i])) return -1;
    long double dot=((long double)a[3]*b[3]+(long double)a[2]*b[2]);
    dot+=(long double)a[0]*b[0];dot+=(long double)a[1]*b[1];
    int negate=dot<0;if (negate) dot=-dot;
    double first;long double second;
    if (1.0L-dot>(long double)0.00001) {
        long double angle=pose_atan(sqrtl((1.0L+dot)*(1.0L-dot)),dot);
        double stored_angle=(double)angle;
        double reciprocal=(double)(1.0L/pose_sin(angle));
        first=(double)(pose_sin((1.0L-fraction)*stored_angle)*reciprocal);
        second=pose_sin((long double)stored_angle*fraction)*reciprocal;
    } else {first=(double)(1.0L-fraction);second=fraction;}
    float next[4];
    for (unsigned i=0;i<4;++i) {
        long double target=negate?-(long double)b[i]:b[i];
        next[i]=(float)(target*second+(long double)a[i]*first);
        if (!isfinite(next[i])) return -1;
    }
    memcpy(out,next,sizeof next);return 0;
}

int messiah_pose_frame(const MessiahAnimationSequence *seq,uint32_t packed,MessiahPoseFrame *out) {
    if (!seq || !out || !seq->field0 || seq->field0>seq->track_count || seq->track_count<2) return -1;
    MessiahPoseFrame next={0};next.packed_frame=packed;next.row=packed>>16;
    next.fraction=(float)(packed&65535)*0x1p-16f;
    if (next.row>=seq->field0) {
        next.row=seq->field0-1;next.packed_frame=next.row<<16;
    }
    MessiahAnimationTrack current,following,first,second;
    if (messiah_animation_sequence_track(seq,next.row,&current)) return -1;
    int final=next.row+1>=seq->field0;
    if (final) {
        if (messiah_animation_sequence_track(seq,0,&first) ||
            messiah_animation_sequence_track(seq,1,&second)) return -1;
    } else if (messiah_animation_sequence_track(seq,next.row+1,&following)) return -1;
    double fraction=next.fraction,remaining=1.0-fraction;
    for (unsigned i=0;i<3;++i) {
        long double target=final?((long double)second.values[i]-first.values[i])+current.values[i]:following.values[i];
        long double value=final?target*fraction+(long double)current.values[i]*remaining:
            (long double)current.values[i]*remaining+target*fraction;
        next.root[i]=(float)value;
        if (!isfinite(next.root[i])) return -1;
    }
    *out=next;return 0;
}

static uint16_t pose_u16(const uint8_t *p) {return (uint16_t)(p[0]|(unsigned)p[1]<<8);}
static float pose_float(const uint8_t *p) {float v;memcpy(&v,p,4);return v;}
int messiah_pose_evaluate(const void *nodes,size_t nodes_size,size_t count,
    const MessiahAnimationSequence *first,uint16_t first_flags,float scale,
    const MessiahAnimationSequence *second,uint16_t second_flags,float second_scale,
    const float view[12],size_t limit,MessiahPoseState *state,
    float *poses,size_t pose_floats,float *viewposes,size_t viewpose_floats) {
    if (!nodes || !first || !state || !poses || !count || count>UINT16_MAX ||
        count>nodes_size/140 || first->sample_count!=count || pose_floats/12<count ||
        !isfinite(scale) || (state->flags&0x10000)) return -1;
    int viewed=(state->flags&4)!=0;
    if (viewed && (!view || !viewposes || viewpose_floats/12<count)) return -1;
    if (second && (!second->field0 || second->field0>second->track_count ||
        second->sample_count!=count || !isfinite(second_scale) || !isfinite(state->blend))) return -1;
    size_t bytes=count*12*sizeof(float),total=bytes*(viewed?2:1);
    if (total>limit) return -1;
    const uint8_t *ns=nodes;
    for (size_t i=0;i<count;++i) {
        uint16_t parent=pose_u16(ns+i*140+12);
        if ((!i && parent!=UINT16_MAX) || (i && parent>=i)) return -1;
        for (unsigned j=0;j<3;++j) if (!isfinite(pose_float(ns+i*140+j*4))) return -1;
    }
    MessiahPoseState next=*state;MessiahPoseFrame frame;MessiahAnimationTrack track,other;
    if (messiah_pose_frame(first,next.packed_frame,&frame) ||
        messiah_animation_sequence_track(first,frame.row,&track)) return -1;
    next.packed_frame=frame.packed_frame;
    long double height=(long double)track.values[1]*scale-pose_float(ns+4);
    if (second) {
        if (next.second_frame>=second->field0) next.second_frame=0;
        if (messiah_animation_sequence_track(second,next.second_frame,&other)) return -1;
        if (!(second_flags&0x80)) height=height*(1.0L-next.blend)+
            ((long double)other.values[1]*second_scale-pose_float(ns+4))*next.blend;
    }
    next.actor_height=(first_flags&0x80)?0:(float)height;
    next.frame_height=(float)((long double)track.values[1]*scale);
    if (!isfinite(next.actor_height) || !isfinite(next.frame_height)) return -1;
    if (next.flags&1) next.flags&=~1u;
    else for (unsigned j=0;j<3;++j) {
        float delta=(float)((long double)frame.root[j]-next.previous_root[j]);
        next.delta[j]=(float)((long double)delta*scale);
        if (!isfinite(next.delta[j])) return -1;
    }
    memcpy(next.previous_root,frame.root,sizeof frame.root);
    float *scratch=malloc(total);if (!scratch) return -1;
    int result=-1;
    for (size_t i=0;i<count;++i) {
        float q[4],b[4],local[12];
        if (messiah_animation_sequence_sample(first,frame.row,(uint32_t)i,q)) goto done;
        if (second && (messiah_animation_sequence_sample(second,next.second_frame,(uint32_t)i,b) ||
            messiah_pose_interpolate(q,b,next.blend,q))) goto done;
        if (messiah_pose_quaternion(q,local)) goto done;
        if (!i) {
            next.world[10]=(float)((long double)next.world[10]+next.actor_height);
            if (messiah_pose_compose(local,next.world,scratch)) goto done;
            next.world[10]=(float)((long double)next.world[10]-next.actor_height);
            if (!isfinite(next.world[10])) goto done;
        } else {
            for (unsigned j=0;j<3;++j) local[9+j]=pose_float(ns+i*140+j*4);
            if (messiah_pose_compose(local,scratch+12*pose_u16(ns+i*140+12),scratch+i*12)) goto done;
        }
    }
    if (viewed) for (size_t i=0;i<count;++i)
        if (messiah_pose_compose(scratch+i*12,view,scratch+count*12+i*12)) goto done;
    memcpy(poses,scratch,bytes);if (viewed) memcpy(viewposes,scratch+count*12,bytes);
    *state=next;result=0;
done:
    free(scratch);return result;
}

int messiah_pose_animation_scale(float model_height,
    const MessiahAnimationSequence *sequence,float *out) {
    if (!sequence || !out || !isfinite(model_height)) return -1;
    float height;memcpy(&height,&sequence->field4,sizeof height);
    if (!isfinite(height) || fabsl((long double)height)<(long double)0.00001) return -1;
    /* Original46d710 spills an extended quotient to double, then46d750 tofloat. */
    double quotient=(double)((long double)model_height/height);
    float value=(float)quotient;if (!isfinite(value)) return -1;
    *out=value;return 0;
}

int messiah_pose_end_rotation(int16_t degrees,float orientation[12],float rotation[12]) {
    if (!orientation || !rotation) return -1;
    uintptr_t a=(uintptr_t)orientation,b=(uintptr_t)rotation;
    if (a>=b ? a-b<12*sizeof(float) : b-a<12*sizeof(float)) return -1;
    if (!degrees) return 0;
    float radians=(float)((long double)degrees*(long double)0.017453292519944444);
    double sine=(double)sinl((long double)radians);
    float cosine=(float)cosl((long double)radians),r[12]={0},next[12];
    r[0]=r[8]=cosine;r[2]=(float)-sine;r[6]=(float)sine;r[4]=1;
    if (messiah_pose_compose(r,orientation,next)) return -1;
    memcpy(orientation,next,sizeof next);memcpy(rotation,r,sizeof r);return 0;
}

int messiah_pose_root_motion(uint16_t flags,uint16_t runtime_flags186,
    const int16_t motion[3],const float velocity[3],const float orientation[12],
    MessiahRootMotion *state) {
    if (!motion || !velocity || !state || (!(runtime_flags186&0x4000) && !orientation)) return -1;
    MessiahRootMotion next=*state;float local[3];
    if (!(flags&0x80)) next.delta[1]=0;
    if (flags&4) for (unsigned j=0;j<3;++j) next.delta[j]=0;
    for (unsigned j=0;j<3;++j) {
        if (!isfinite(next.delta[j]) || !isfinite(velocity[j]) || !isfinite(next.position[j])) return -1;
        long double v=(long double)motion[j]*(long double)0.1;
        v+=next.delta[j];v+=velocity[j];local[j]=(float)v;
        if (!isfinite(local[j])) return -1;
    }
    if (!(runtime_flags186&0x4000)) for (unsigned j=0;j<3;++j) {
        if (!isfinite(orientation[j]) || !isfinite(orientation[3+j]) || !isfinite(orientation[6+j])) return -1;
        long double v=(long double)local[2]*orientation[6+j];
        v+=(long double)orientation[3+j]*local[1];
        v+=(long double)orientation[j]*local[0];
        float world=(float)v;
        next.position[j]=(float)((long double)world+next.position[j]);
        if (!isfinite(world) || !isfinite(next.position[j])) return -1;
    }
    *state=next;return 0;
}

int messiah_pose_action_transform(uint16_t action_rotation,
    const float orientation[12],const float stored_rotation[12],float out[12]) {
    if (!orientation || !out) return -1;
    if (action_rotation) return messiah_pose_compose(stored_rotation,orientation,out);
    float next[12];
    for (unsigned j=0;j<12;++j) {
        if (!isfinite(orientation[j])) return -1;
        next[j]=orientation[j];
    }
    memcpy(out,next,sizeof next);return 0;
}

#include "messiah_collision.h"

int messiah_pose_apply_rotation(uint8_t type,uint16_t *runtime_flags,float delta[3],
    float orientation[12],float alternate[12],uint8_t is_player,float camera[3]) {
    if (!delta) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(delta[i])) return -1;
    if (delta[0]==0 && delta[1]==0 && delta[2]==0) return 0;
    if (!runtime_flags || !orientation || ((type&0x20) && !alternate) || (is_player && !camera)) return -1;
    float rotation[12],next[12],camera_next[3];
    const float *parent=(type&0x20) && (*runtime_flags&0x10)?alternate:orientation;
    if (messiah_collision_rotation(delta,rotation) || messiah_pose_compose(rotation,parent,next)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(orientation[9+i])) return -1;
        next[9+i]=orientation[9+i];
        if (is_player) {
            if (!isfinite(camera[i])) return -1;
            camera_next[i]=(float)((long double)camera[i]-delta[i]);
            if (!isfinite(camera_next[i])) return -1;
        }
    }
    if (type&0x20) {memcpy(alternate,next,sizeof next);*runtime_flags|=0x10;}
    else memcpy(orientation,next,sizeof next);
    if (is_player) memcpy(camera,camera_next,sizeof camera_next);
    memset(delta,0,3*sizeof(float));return 0;
}

int messiah_pose_offset_change(float offset[3],float previous[3],float current[3],
    const float delta[3],const float previous_orientation[12],
    const float current_orientation[12],MessiahOffsetCollision collision,void *context) {
    if (!offset || !previous || !current || !delta || !collision) return -1;
    float old_rotated[3],new_offset[3],new_rotated[3],start[3],end[3],response[3];
    if (messiah_collision_transform(offset,previous_orientation,0,old_rotated)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(delta[i]) || !isfinite(previous[i]) || !isfinite(current[i])) return -1;
        new_offset[i]=(float)((long double)offset[i]+delta[i]);
        if (!isfinite(new_offset[i])) return -1;
    }
    if (messiah_collision_transform(new_offset,current_orientation,0,new_rotated)) return -1;
    for (unsigned i=0;i<3;++i) {
        start[i]=(float)((long double)previous[i]+old_rotated[i]);
        end[i]=(float)((long double)current[i]+new_rotated[i]);
        if (!isfinite(start[i]) || !isfinite(end[i])) return -1;
    }
    uint32_t contacts=0;
    int status=collision(context,start,end,response,&contacts);
    if (status) return status;
    if (contacts) for (unsigned i=0;i<3;++i) {
        if (!isfinite(response[i])) return -1;
        response[i]=(float)((long double)response[i]-new_rotated[i]);
        if (!isfinite(response[i])) return -1;
    }
    memcpy(offset,new_offset,sizeof new_offset);
    if (contacts) {memcpy(previous,response,sizeof response);memcpy(current,response,sizeof response);}
    return 0;
}
