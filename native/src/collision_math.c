#include "messiah_collision.h"
#include <math.h>
#include <float.h>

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

int messiah_collision_plane_gate(const float start[3],const float end[3],
    const float vertex[3],const float normal[3],float radius,float distances[2]) {
    long double plane,first,last;
    double rounded_plane;
    float a,b;
    if (!start || !end || !vertex || !normal || !distances || !isfinite(radius)) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(start[i]) || !isfinite(end[i]) || !isfinite(vertex[i]) ||
            !isfinite(normal[i])) return -1;
    plane=-(long double)normal[0]*vertex[0];
    plane-=(long double)normal[1]*vertex[1];
    plane-=(long double)normal[2]*vertex[2];
    rounded_plane=(double)plane;
    first=(long double)normal[2]*start[2]+(long double)normal[1]*start[1];
    first+=(long double)normal[0]*start[0];
    first+=plane;
    if (first<radius) return 0;
    last=(long double)end[2]*normal[2]+(long double)end[1]*normal[1];
    last+=(long double)end[0]*normal[0];
    last+=rounded_plane;
    if (!(radius>last)) return 0;
    /* Original stages last through double, but retains first in x87 until
     * the float argument stores for the next contact routine. */
    if (fabsl(first)>FLT_MAX || fabsl((long double)(double)last)>FLT_MAX) return -1;
    a=(float)first; b=(float)(double)last;
    if (!isfinite(a) || !isfinite(b)) return -1;
    distances[0]=a; distances[1]=b;
    return 1;
}

int messiah_collision_candidate(const float distances[2],float radius,
    float lower,float upper,float scale,const float start[3],
    const float direction[3],const float normal[3],MessiahCollisionCandidate *out) {
    long double first,last,denominator,fraction,scaled;
    MessiahCollisionCandidate candidate={0};
    if (!distances || !start || !direction || !normal || !out ||
        !isfinite(radius) || !isfinite(lower) || !isfinite(upper) || !isfinite(scale) ||
        !isfinite(distances[0]) || !isfinite(distances[1])) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(start[i]) || !isfinite(direction[i]) || !isfinite(normal[i])) return -1;
    first=(long double)distances[0]-radius;
    last=(long double)distances[1]-radius;
    denominator=first-last;
    if (denominator==0) return 0;
    fraction=first/denominator;
    candidate.fraction=(double)fraction;
    if (!(upper>fraction) || candidate.fraction<lower) return 0;
    scaled=(long double)scale*fraction;
    for (unsigned i=0;i<3;++i) {
        long double position=(long double)direction[i]*scaled+start[i];
        float rounded;
        if (fabsl(position)>FLT_MAX) return -1;
        rounded=(float)position;
        position=(long double)rounded-(long double)radius*normal[i];
        if (fabsl(position)>FLT_MAX) return -1;
        candidate.point[i]=(float)position;
    }
    *out=candidate;
    return 1;
}
