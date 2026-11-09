#include "messiah_pose.h"
#include <math.h>
#include <string.h>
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
