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
