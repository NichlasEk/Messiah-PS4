#include "messiah_collision.h"
#include <math.h>
#include <float.h>
#include <string.h>

int messiah_collision_publish_actor(uint32_t flags,const float orientation[12],
    const float previous_position[3],const float normal[3],const float collision_start[3],
    MessiahActorContactState *state) {
    if (!state || !collision_start) return -1;
    for (unsigned j=0;j<3;++j) if (!isfinite(collision_start[j])) return -1;
    MessiahActorContactState next=*state;
    if (flags&0x180000) {
        if (!orientation || !previous_position || !normal) return -1;
        for (unsigned j=0;j<3;++j) if (!isfinite(normal[j])) return -1;
        if (!isfinite(previous_position[0]) || !isfinite(previous_position[2]) ||
            !isfinite(state->previous_start[0]) || !isfinite(state->previous_start[2])) return -1;
        float n[2]={normal[0],normal[2]},f[2]={orientation[2],-orientation[8]};
        float d[2]={(float)((long double)state->previous_start[0]-previous_position[0]),
            (float)((long double)state->previous_start[2]-previous_position[2])};
        if (messiah_collision_angles(&next.queries,n,f,d)) return -1;
        memcpy(next.normal,normal,sizeof next.normal);
    }
    memcpy(next.previous_start,collision_start,sizeof next.previous_start);
    *state=next;return 0;
}

int messiah_collision_slope(float normal_y,int32_t degrees,uint16_t comparison) {
    long double y=normal_y;
    double angle=(double)(atan2l(sqrtl((1+y)*(1-y)),y)*57.29577951307855);
    /* The x87 unordered flags and the near-vertical cutoff are observable. */
    switch (comparison) {
    case 1: return isnan(angle) || angle==degrees;
    case 2: return !isnan(angle) && angle!=degrees;
    case 3: return angle<degrees;
    case 4: return angle<=degrees;
    case 5: return isnan(angle) || (angle>degrees && angle<89.95);
    case 6: return isnan(angle) || angle>=degrees;
    default: return 0;
    }
}
int messiah_collision_transform(const float input[3],const float matrix[12],
                                int point,float output[3]) {
    float result[3];
    if (!input || !matrix || !output || (point!=0 && point!=1)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(input[i])) return -1;
    for (unsigned i=0;i<(point?12u:9u);++i) if (!isfinite(matrix[i])) return -1;
    for (unsigned i=0;i<3;++i) {
        long double value=(long double)input[2]*matrix[6+i]+(long double)matrix[3+i]*input[1];
        value+=(long double)matrix[i]*input[0];
        if (point) value+=matrix[9+i];
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        result[i]=(float)value;
    }
    for (unsigned i=0;i<3;++i) output[i]=result[i];
    return 0;
}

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

/* 44c656..44c779. Root axes are taken as stored, including model scale. */
int messiah_collision_grab_mask(const float offset[2],const float root[2],
    const float facing[2],float vertical) {
    if (!finite_vector(offset) || !finite_vector(root) || !finite_vector(facing) ||
        !isfinite(vertical)) return -1;
    float direction[2]={offset[0],offset[1]};
    double distance,position,body;
    if (messiah_collision_normalize(direction,&distance) ||
        messiah_collision_angle(root,facing,&body)) return -1;
    if (distance==0) position=2048;
    else if (messiah_collision_angle(root,direction,&position)) return -1;
    position=(position<0?position+4096:position)*(360.0/4096);
    body=(body<0?body+4096:body)*(360.0/4096);
    int mask=0;
    if ((position>=330 || position<=30) && body>=150 && body<=210) mask=1;
    else if (position>30 && position<150 && body>240 && body<300) mask=2;
    else if (position>=150 && position<=210 && (body>=330 || body<=30)) mask=4;
    else if (position>210 && position<330 && body>60 && body<120) mask=8;
    return mask | (vertical<0?16:0);
}

/* PC 44ff50 returns degrees; 450050 uses inclusive edges at 45 and 225.
 * The binary uses 1024/3072 as its bounds in two-way mode. */
int messiah_trigger_quadrant(const float normal[3],const float orientation[12],int mode,float *value) {
    if (!normal || !orientation || !value) return -1;
    float n[2]={normal[0],normal[2]},f[2]={orientation[2],-orientation[8]};
    double length;
    if (messiah_collision_normalize(n,&length) || messiah_collision_normalize(f,&length)) return -1;
    long double dot=(long double)n[1]*f[1]+(long double)n[0]*f[0];
    long double degrees=acosl(fmaxl(-1,fminl(1,dot)))*57.29577951307855;
    if ((long double)f[1]*n[0]-(long double)f[0]*n[1]>0) degrees=-degrees;
    if (degrees<0) degrees+=360;
    if (!mode) *value=degrees>1024 && degrees<3072?0:1;
    else if (degrees<=45 || degrees>=315) *value=0;
    else if (degrees<135) *value=1;
    else if (degrees<=225) *value=2;
    else *value=3;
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

static int store_finite(long double value,float *out) {
    if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
    *out=(float)value; return 0;
}
static void normalize3(float v[3]) {
    long double sum=(long double)v[2]*v[2]+(long double)v[1]*v[1];
    sum+=(long double)v[0]*v[0];
    if (sum!=0) {
        long double inverse=1.0L/sqrtl(sum);
        for (unsigned i=0;i<3;++i) v[i]=(float)((long double)v[i]*inverse);
    }
}
static int project2(const float v[3],const float x[3],const float y[3],float out[2]) {
    for (unsigned i=0;i<2;++i) {
        const float *axis=i?y:x;
        long double value=(long double)v[2]*axis[2]+(long double)v[1]*axis[1];
        value+=(long double)v[0]*axis[0];
        if (store_finite(value,&out[i])) return -1;
    }
    return 0;
}
int messiah_collision_contains(const float vertices[4][3],unsigned corners,
    const float normal[3],const float point[3],double edges[4]) {
    float relative[4][3]={{0}},delta[3],y[3],x[3],projected[4][2],p[2];
    double results[4]={0};
    if (!vertices || !normal || !point || !edges || (corners!=3 && corners!=4)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(normal[i]) || !isfinite(point[i]) || !isfinite(vertices[0][i])) return -1;
        if (store_finite((long double)point[i]-vertices[0][i],&delta[i])) return -1;
        for (unsigned j=1;j<corners;++j) {
            if (!isfinite(vertices[j][i]) ||
                store_finite((long double)vertices[j][i]-vertices[0][i],&relative[j][i])) return -1;
        }
        y[i]=relative[1][i];
    }
    normalize3(y);
    for (unsigned i=0;i<3;++i) {
        unsigned a=(i+1)%3,b=(i+2)%3;
        if (store_finite((long double)y[a]*normal[b]-(long double)y[b]*normal[a],&x[i])) return -1;
    }
    normalize3(x);
    for (unsigned i=0;i<corners;++i)
        if (project2(relative[i],x,y,projected[i])) return -1;
    if (project2(delta,x,y,p)) return -1;
    for (unsigned i=0;i<corners;++i) {
        const float *a=projected[i],*b=projected[(i+1)%corners];
        long double dx=-((long double)b[0]-a[0]),dy=(long double)b[1]-a[1];
        long double first=(long double)p[1]*dx+(long double)p[0]*dy;
        long double second=-(long double)a[0]*dy-dx*a[1];
        long double value=first+second;
        if (value<(long double)-0.09f) return 0;
        results[i]=(double)value;
    }
    for (unsigned i=0;i<4;++i) edges[i]=results[i];
    return 1;
}

int messiah_collision_motion_sphere(const float start[3],const float direction[3],
    float scale,float body_radius,float center[3],float *radius) {
    float result[3],r;
    long double half,value;
    if (!start || !direction || !center || !radius || !isfinite(scale) ||
        !isfinite(body_radius) || scale<0 || body_radius<0) return -1;
    half=(long double)scale*0.5L;
    value=half+body_radius;
    if (value>FLT_MAX) return -1;
    r=(float)value;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(start[i]) || !isfinite(direction[i])) return -1;
        value=(long double)direction[i]*half+start[i];
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        result[i]=(float)value;
    }
    for (unsigned i=0;i<3;++i) center[i]=result[i];
    *radius=r;
    return 0;
}

int messiah_collision_vertex_time(double a,double b,double discriminant,
    float upper,double *fraction) {
    long double inverse,root,plus_extended;
    double plus,minus,selected=1;
    if (!fraction || !isfinite(a) || a<=0 || !isfinite(b) ||
        !isfinite(discriminant) || !isfinite(upper)) return -1;
    if (discriminant<=0) return 0;
    inverse=1.0L/(2.0L*a);
    root=sqrtl((long double)discriminant);
    plus_extended=(-(long double)b+root)*inverse;
    plus=(double)plus_extended;
    minus=(double)((-(long double)b-root)*inverse);
    if (!(plus_extended>0 && plus<1) && !(minus>0 && minus<1)) return 0;
    if (plus>0 && plus<1) selected=plus;
    if (minus<selected && minus>0 && minus<1) selected=minus;
    if (selected>=upper) return 0;
    *fraction=selected;
    return 1;
}

int messiah_collision_vertex(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int special,const float vertex[3],const float center[3],
    float sphere_radius,float response_scale) {
    long double delta[3],offset[3],a,b,discriminant,distance,cc;
    float normal[3];double fraction;
    int result;
    if (!sweep || !face || !vertex || !center || !isfinite(sphere_radius) ||
        sphere_radius<0 || !isfinite(response_scale) || !isfinite(sweep->radius) ||
        sweep->radius<=0 || !isfinite(sweep->upper)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(vertex[i]) || !isfinite(center[i]) || !isfinite(sweep->start[i]) ||
            !isfinite(sweep->end[i]) || !isfinite(sweep->direction[i])) return -1;
        delta[i]=(long double)vertex[i]-center[i];
    }
    distance=delta[2]*delta[2]+delta[1]*delta[1];distance+=delta[0]*delta[0];
    if ((long double)sphere_radius*sphere_radius<=distance) return 0;
    for (unsigned i=0;i<3;++i) {
        delta[i]=(long double)sweep->start[i]-sweep->end[i];
        /* Original x/y are reloaded from float stores; z stays extended. */
        if (i<2) {
            if (fabsl(delta[i])>FLT_MAX) return -1;
            delta[i]=(float)delta[i];
        }
        offset[i]=(long double)sweep->start[i]-vertex[i];
    }
    a=delta[2]*delta[2]+delta[1]*delta[1];a+=delta[0]*delta[0];
    b=(2*delta[2])*(-offset[2])+(2*delta[1])*(-offset[1]);
    b+=(delta[0]*2)*(-offset[0]);
    cc=offset[1]*offset[1]+offset[2]*offset[2];cc+=offset[0]*offset[0];
    cc-=(long double)sweep->radius*sweep->radius;
    discriminant=b*b-(cc*4)*a;
    if (discriminant<=0 || a==0) return 0;
    result=messiah_collision_vertex_time((double)a,(double)b,(double)discriminant,sweep->upper,&fraction);
    if (result!=1) return result;
    for (unsigned i=0;i<3;++i) {
        long double value=(long double)sweep->direction[i]*((long double)fraction*response_scale)+sweep->start[i];
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        value=((long double)(float)value-vertex[i])*(1.0L/sweep->radius);
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        normal[i]=(float)value;
    }
    sweep->upper=(float)fraction;sweep->response_marker=1;
    for (unsigned i=0;i<3;++i) sweep->normal[i]=normal[i];
    if (special) face->special_object=object;
    return 1;
}

int messiah_collision_edge_project(const float a[3],const float b[3],
    const float normal[3],const float start[3],const float end[3],
    MessiahCollisionEdgeProjection *out) {
    MessiahCollisionEdgeProjection result={0};
    float edge[3],relative_start[3],relative_end[3],matrix[12]={0};
    long double length,squared;
    if (!a || !b || !normal || !start || !end || !out) return -1;
    for (unsigned i=0;i<3;++i) {
        long double e=(long double)b[i]-a[i],s=(long double)start[i]-a[i],t=(long double)end[i]-a[i];
        if (!isfinite(e) || !isfinite(s) || !isfinite(t) || !isfinite(normal[i]) ||
            fabsl(e)>FLT_MAX || fabsl(s)>FLT_MAX || fabsl(t)>FLT_MAX) return -1;
        edge[i]=(float)e;relative_start[i]=(float)s;relative_end[i]=(float)t;
    }
    squared=(long double)edge[2]*edge[2]+(long double)edge[1]*edge[1];
    squared+=(long double)edge[0]*edge[0];
    length=sqrtl(squared);result.length=(double)length;
    if (squared!=0) {
        long double inverse=1.0L/length;
        for (unsigned i=0;i<3;++i) edge[i]=(float)((long double)edge[i]*inverse);
    }
    for (unsigned i=0;i<3;++i) {
        unsigned j=(i+1)%3,k=(i+2)%3;
        long double cross=(long double)edge[j]*normal[k]-(long double)edge[k]*normal[j];
        if (!isfinite(cross) || fabsl(cross)>FLT_MAX) return -1;
        matrix[3*i]=(float)cross;matrix[3*i+1]=normal[i];matrix[3*i+2]=edge[i];
    }
    if (messiah_collision_transform(relative_start,matrix,0,result.start) ||
        messiah_collision_transform(relative_end,matrix,0,result.end)) return -1;
    for (unsigned i=0;i<9;++i) result.matrix[i]=matrix[i];
    *out=result;
    return 0;
}

int messiah_collision_edge(MessiahCollisionSweep *sweep,const float a[3],
    const float b[3],const float normal[3]) {
    MessiahCollisionEdgeProjection p;
    float dx,dy,local[3],world[3];
    long double dy_extended,squared,inverse,ny,coefficient,disc,plus_ext,minus_ext;
    double stored_squared,stored_b,stored_disc,plus,minus,along;
    if (!sweep || !isfinite(sweep->scale) || sweep->scale<=0 ||
        !isfinite(sweep->radius) || sweep->radius<=0 || !isfinite(sweep->upper)) return -1;
    if (messiah_collision_edge_project(a,b,normal,sweep->start,sweep->end,&p)) return -1;
    squared=(long double)p.end[0]-p.start[0];
    dy_extended=(long double)p.end[1]-p.start[1];
    if (fabsl(squared)>FLT_MAX || fabsl(dy_extended)>FLT_MAX) return -1;
    dx=(float)squared;dy=(float)dy_extended;
    squared=(long double)dx*dx+dy_extended*dy_extended;
    if (squared<=0) return 0;
    stored_squared=(double)squared;
    inverse=1.0L/sqrtl((long double)stored_squared);
    dx=(float)((long double)dx*inverse);
    ny=(long double)dy*inverse;dy=(float)ny;
    coefficient=(-(long double)dx*2)*(-(long double)p.start[0]);
    coefficient+=(-(long double)p.start[1])*(-ny*2);
    disc=(long double)p.start[1]*p.start[1]+(long double)p.start[0]*p.start[0];
    disc-=(long double)sweep->radius*sweep->radius;
    disc=coefficient*coefficient-disc*4;
    if (disc<0) return 0;
    stored_b=(double)coefficient;stored_disc=(double)disc;
    if (stored_disc!=0) stored_disc=(double)sqrtl((long double)stored_disc);
    inverse=1.0L/sweep->scale;
    plus_ext=(-(long double)stored_b+stored_disc)*0.5L*inverse;
    minus_ext=(-(long double)stored_b-stored_disc)*0.5L*inverse;
    plus=(double)plus_ext;minus=(double)minus_ext;
    /* Original compares extended roots first, then stored double entry root. */
    if (plus_ext<minus_ext) {
        if (plus<=0) return 0;
        minus=plus;
    } else if (minus>=plus || minus<=0) return 0;
    if (minus>=sweep->upper || minus>=1) return 0;
    squared=(1.0L-minus)*p.start[2]+(long double)minus*p.end[2];
    along=(double)squared;
    if (squared<0 || along>p.length) return 0;
    squared=(long double)minus*sweep->scale;
    local[0]=(float)((long double)dx*squared+p.start[0]);
    local[1]=(float)((long double)dy*squared+p.start[1]);local[2]=0;
    for (unsigned i=0;i<3;++i) {
        long double value=(long double)local[2]*p.matrix[3*i+2]+(long double)p.matrix[3*i+1]*local[1];
        value+=(long double)p.matrix[3*i]*local[0];
        if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
        world[i]=(float)value;
    }
    squared=(long double)world[2]*world[2]+(long double)world[1]*world[1];
    squared+=(long double)world[0]*world[0];
    inverse=squared==0?0:1.0L/sqrtl(squared);
    for (unsigned i=0;i<3;++i) world[i]=(float)((long double)world[i]*inverse);
    sweep->upper=(float)minus;sweep->response_marker=1;
    for (unsigned i=0;i<3;++i) sweep->normal[i]=world[i];
    return 1;
}

int messiah_collision_boundary(MessiahCollisionSweep *sweep,MessiahCollisionFace *face,
    uint32_t object,int special,const float vertices[4][3],unsigned corners,
    const float normal[3],const float center[3],float sphere_radius,float response_scale) {
    MessiahCollisionSweep tentative;
    MessiahCollisionFace contact;
    int hit=0,result;
    if (!sweep || !face || !vertices || !normal || !center || (corners!=3 && corners!=4)) return -1;
    tentative=*sweep;contact=*face;
    for (unsigned i=0;i<corners;++i) {
        result=messiah_collision_vertex(&tentative,&contact,object,special,vertices[i],center,sphere_radius,response_scale);
        if (result<0) return result;
        hit|=result;
        result=messiah_collision_edge(&tentative,vertices[i],vertices[(i+1)%corners],normal);
        if (result<0) return result;
        hit|=result;
    }
    if (hit) { *sweep=tentative;*face=contact; }
    return hit;
}

int messiah_collision_response_motion(MessiahCollisionSweep *sweep,
    unsigned iterations_left,uint32_t *flags,MessiahCollisionMotion *motion) {
    MessiahCollisionMotion updated_motion;
    MessiahCollisionSweep next;
    long double traveled,remaining,dot,squared,length;
    double projected[3],negative_dot;
    uint32_t updated_flags;
    if (!sweep || !flags || !iterations_left || !isfinite(sweep->scale) ||
        sweep->scale<=0 || !isfinite(sweep->upper) || sweep->upper<0 || sweep->upper>1) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(sweep->start[i]) || !isfinite(sweep->end[i]) ||
            !isfinite(sweep->direction[i]) || !isfinite(sweep->normal[i])) return -1;
    if (motion) {
        updated_motion=*motion;
        if (!isfinite(motion->scale)) return -1;
        for (unsigned i=0;i<3;++i)
            if (!isfinite(motion->direction[i]) || !isfinite(motion->projected[i])) return -1;
    }
    if (sweep->upper==1) return 0;
    next=*sweep;
    updated_flags=*flags | (fabsl((long double)sweep->normal[1])>(long double)0.7?UINT32_C(0x80000):UINT32_C(0x100000));
    traveled=(long double)sweep->scale*sweep->upper;
    if (traveled>1) {
        traveled-=1;
        for (unsigned i=0;i<3;++i) {
            long double value=(long double)sweep->direction[i]*traveled+sweep->start[i];
            if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
            next.start[i]=(float)value;
        }
    }
    if (iterations_left==1) {
        for (unsigned i=0;i<3;++i) next.end[i]=next.start[i];
    } else {
        dot=(long double)sweep->normal[1]*sweep->direction[1]+(long double)sweep->normal[2]*sweep->direction[2];
        dot+=(long double)sweep->normal[0]*sweep->direction[0];
        negative_dot=(double)-dot;
        for (unsigned i=0;i<3;++i) {
            if (!motion) {
                projected[i]=(double)((long double)negative_dot*sweep->normal[i]+sweep->direction[i]);
            } else if (motion->scale>0) {
                long double value=(long double)motion->scale*negative_dot;
                value=value*sweep->normal[i]+sweep->direction[i];
                if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
                updated_motion.direction[i]=(float)value;
                projected[i]=updated_motion.projected[i]=(double)value;
            } else {
                updated_motion.direction[i]=sweep->direction[i];
                projected[i]=motion->projected[i];
            }
        }
        if (motion) updated_motion.scale=sweep->scale;
        remaining=(long double)sweep->scale-traveled;
        for (unsigned i=0;i<3;++i) {
            long double value=(long double)projected[i]*remaining+next.start[i];
            if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
            value=(long double)(float)value+(long double)1.0099999904632568f*sweep->normal[i];
            if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
            next.end[i]=(float)value;
            value=(long double)next.end[i]-next.start[i];
            if (!isfinite(value) || fabsl(value)>FLT_MAX) return -1;
            next.direction[i]=(float)value;
        }
        squared=(long double)next.direction[2]*next.direction[2]+(long double)next.direction[1]*next.direction[1];
        squared+=(long double)next.direction[0]*next.direction[0];
        length=sqrtl(squared);
        if (length>FLT_MAX) return -1;
        next.scale=(float)length;
        if (squared!=0) {
            long double inverse=1.0L/length;
            for (unsigned i=0;i<3;++i) next.direction[i]=(float)((long double)next.direction[i]*inverse);
        }
    }
    *sweep=next;*flags=updated_flags;
    if (motion) *motion=updated_motion;
    return 1;
}

int messiah_collision_response_step(MessiahCollisionSweep *sweep,
    unsigned iterations_left,uint32_t *flags) {
    return messiah_collision_response_motion(sweep,iterations_left,flags,0);
}

static long double rotation_trig(long double angle,int cosine) {
#if defined(__i386__) || defined(__x86_64__)
    long double result;
    if (cosine) __asm__("fcos" : "=t"(result) : "0"(angle));
    else __asm__("fsin" : "=t"(result) : "0"(angle));
    return result;
#else
    return cosine?cosl(angle):sinl(angle);
#endif
}
int messiah_collision_rotation(const float angles[3],float output[12]) {
    if (!angles || !output) return -1;
    float out[12];
    float s[3],c[3];
    for (unsigned i=0;i<3;++i) {
        float angle=angles[i];
        if (!isfinite(angle)) return -1;
        long double product=(long double)0x1.921fb6p-10f*angle;
        s[i]=(float)(double)rotation_trig(i?(long double)(double)product:product,0);
        c[i]=(float)(double)rotation_trig((long double)(double)product,1);
    }
    float x[12]={1,0,0,0,c[0],s[0],0,-s[0],c[0],0,0,0};
    float y[12]={c[1],0,-s[1],0,1,0,s[1],0,c[1],0,0,0};
    float z[12]={c[2],s[2],0,-s[2],c[2],0,0,0,1,0,0,0},combined[12]={0};
    for (unsigned i=0;i<3;++i)
        if (messiah_collision_transform(y+i*3,z,0,combined+i*3)) return -1;
    for (unsigned i=0;i<3;++i)
        if (messiah_collision_transform(x+i*3,combined,0,out+i*3)) return -1;
    out[9]=out[10]=out[11]=0;
    for (unsigned i=0;i<12;++i) output[i]=out[i];
    return 0;
}
