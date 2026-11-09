#include "messiah_collision.h"
#include <math.h>

static int finite_vector(const float v[2]) {
    return v && isfinite(v[0]) && isfinite(v[1]);
}

int messiah_collision_normalize(float vector[2],double *length) {
    long double x,y,squared,magnitude,inverse;
    if (!finite_vector(vector) || !length) return -1;
    x=vector[0]; y=vector[1];
    squared=y*y+x*x;
    magnitude=sqrtl(squared);
    if (squared!=0) {
        inverse=1.0L/magnitude;
        vector[0]=(float)(x*inverse);
        vector[1]=(float)(y*inverse);
    }
    *length=(double)magnitude;
    return 0;
}

int messiah_collision_angle(const float a[2],const float b[2],double *angle) {
    long double dot,cross,x,value;
    if (!finite_vector(a) || !finite_vector(b) || !angle) return -1;
    dot=(long double)b[1]*a[1]+(long double)b[0]*a[0];
    if (dot>1) dot=1;
    if (dot<-1) dot=-1;
    x=-dot;
    value=atan2l(sqrtl((1+x)*(1-x)),x);
    /* Original double and float constants, respectively. */
    value*=(long double)57.29577951307855;
    cross=-(long double)b[0]*a[1]+(long double)b[1]*a[0];
    if (cross>0) value=-value;
    value*=(long double)11.377778053283691f;
    *angle=(double)value;
    return 0;
}

int messiah_collision_angles(MessiahCollisionState *state,const float normal[2],
                             const float facing[2],const float displacement[2]) {
    float n[2],f[2],d[2];
    double length,face_angle,angle;
    if (!state || !finite_vector(normal) || !finite_vector(facing) ||
        !finite_vector(displacement)) return -1;
    n[0]=normal[0]; n[1]=normal[1];
    f[0]=facing[0]; f[1]=facing[1];
    d[0]=displacement[0]; d[1]=displacement[1];
    messiah_collision_normalize(n,&length);
    messiah_collision_normalize(f,&length);
    messiah_collision_normalize(d,&length);
    messiah_collision_angle(n,f,&face_angle);
    messiah_collision_angle(n,d,&angle);
    state->angle=(int16_t)angle;
    state->face_angle=(int16_t)face_angle;
    state->valid|=MESSIAH_COLLISION_ANGLE|MESSIAH_COLLISION_FACE;
    return 0;
}
