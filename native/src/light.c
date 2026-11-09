#include "messiah_light.h"
#include "messiah_collision.h"
#include <math.h>
int messiah_light_refresh(void *context,const float position[3],float radius,
    float contribution[3]) {
    MessiahLightRefreshContext *c=context;
    if (!c) return -1;
    return messiah_light_evaluate(c->lights,c->count,0,position,radius,c->matrix,
        c->projection,c->budget,c->workspace,contribution);
}
int messiah_light_project(const float position[3],const float matrix[12],
    float projection,MessiahLightProjection *out) {
    if (!out || !isfinite(projection)) return -1;
    MessiahLightProjection next=*out;
    if (messiah_collision_transform(position,matrix,1,next.position)) return -1;
    if (next.position[2]!=0) {
        long double scale=(long double)projection/next.position[2];
        next.scale=(float)scale;
        next.screen[0]=(float)(-(long double)next.position[0]*scale);
        next.screen[1]=(float)((long double)next.position[1]*next.scale);
        if (!isfinite(next.scale) || !isfinite(next.screen[0]) || !isfinite(next.screen[1])) return -1;
    }
    *out=next;return 0;
}
static int overlaps(const MessiahLightBounds *light,uint32_t owner,
    const float point[3],float radius) {
    if (light->owner && owner && light->owner!=owner) return 0;
    long double z=(long double)light->position[2]-point[2];
    long double y=(long double)light->position[1]-point[1];
    long double x=(long double)light->position[0]-point[0];
    long double reach=(long double)light->radius+radius;
    return reach*reach>((z*z+y*y)+x*x);
}
int messiah_light_select(const MessiahLightBounds *lights,size_t count,
    uint32_t owner,const float position[3],float radius,size_t budget,
    size_t *indices,size_t capacity,size_t *selected) {
    if ((!lights && count) || !position || !selected || (!indices && capacity) ||
        !isfinite(radius)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    if (count>budget) return -2;
    size_t n=0;
    for (size_t i=0;i<count;++i) {
        if (!isfinite(lights[i].radius)) return -1;
        for (unsigned j=0;j<3;++j) if (!isfinite(lights[i].position[j])) return -1;
        if (overlaps(&lights[i],owner,position,radius)) ++n;
    }
    if (n>capacity) return -2;
    n=0;
    for (size_t i=0;i<count;++i)
        if (overlaps(&lights[i],owner,position,radius)) indices[n++]=i;
    *selected=n;return 0;
}

static long double plane_value(const float plane[4],const float point[3]) {
    return (((long double)plane[2]*point[2]+(long double)point[1]*plane[1])+
        (long double)point[0]*plane[0])+plane[3];
}
int messiah_light_spotlight(const float direction[3],const float matrix[12],
    MessiahPreparedLight *light) {
    float d[3],planes[2][4];
    if (!light || !isfinite(light->extent) ||
        messiah_collision_transform(direction,matrix,0,d)) return -1;
    long double delta[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(light->projected.position[i])) return -1;
        delta[i]=(long double)light->extent*d[i];
        planes[0][i]=d[i];planes[1][i]=-d[i];
    }
    const float *p=light->projected.position;
    planes[0][3]=(float)(((-(long double)d[0]*(p[0]+delta[0]))-
        (p[1]+delta[1])*d[1])-(p[2]+delta[2])*d[2]);
    planes[1][3]=(float)((((p[0]-delta[0])*d[0])-
        (p[1]-delta[1])*(-(long double)d[1]))-(p[2]-delta[2])*(-(long double)d[2]));
    if (!isfinite(planes[0][3]) || !isfinite(planes[1][3])) return -1;
    for (unsigned i=0;i<2;++i) for (unsigned j=0;j<4;++j) light->planes[i][j]=planes[i][j];
    return 0;
}
int messiah_light_accumulate(const MessiahPreparedLight *lights,size_t count,
    const MessiahLightProjection *point,size_t budget,float out[2][3]) {
    if ((!lights && count) || !point || !out) return -1;
    if (count>budget) return -2;
    if (!count) return 0;
    for (unsigned j=0;j<3;++j) if (!isfinite(point->position[j])) return -1;
    float result[2][3]={{0}};
    for (size_t i=0;i<count;++i) {
        const MessiahPreparedLight *l=&lights[i];long double factor;
        for (unsigned j=0;j<3;++j)
            if (!isfinite(l->color[j]) || !isfinite(l->projected.position[j])) return -1;
        if (!isfinite(l->radius_squared) || !isfinite(l->inverse_squared)) return -1;
        if (l->flags&1) {
            if (!isfinite(l->radius) || !isfinite(l->projected.scale)) return -1;
            for (unsigned j=0;j<2;++j)
                if (!isfinite(point->screen[j]) || !isfinite(l->projected.screen[j])) return -1;
            long double y=(long double)point->screen[1]-l->projected.screen[1];
            long double x=(long double)point->screen[0]-l->projected.screen[0];
            long double squared=y*y+x*x;
            if (!(l->radius_squared>squared)) continue;
            long double projected_radius=(long double)l->radius*l->projected.scale;
            double projected_squared=(double)(projected_radius*projected_radius);
            double distance=(double)squared;
            if (l->projected.position[2]<=0 ||
                (long double)point->position[2]-l->radius>=l->projected.position[2]) continue;
            factor=projected_squared>=distance ? 1.0L-(long double)distance*l->inverse_squared :
                (long double)projected_squared/distance;
        } else {
            long double z=(long double)l->projected.position[2]-point->position[2];
            long double y=(long double)l->projected.position[1]-point->position[1];
            long double x=(long double)l->projected.position[0]-point->position[0];
            long double squared=(z*z+y*y)+x*x;
            if (!(l->radius_squared>squared)) continue;
            double distance=(double)squared;
            if (l->flags&8) factor=1.0L-(long double)l->inverse_squared*distance;
            else if (l->flags&16) {
                for (unsigned p=0;p<2;++p) for (unsigned j=0;j<4;++j)
                    if (!isfinite(l->planes[p][j])) return -1;
                if (plane_value(l->planes[0],point->position)>=0) continue;
                long double plane=plane_value(l->planes[1],point->position);
                if (plane>=0) continue;
                if (!isfinite(l->extent) || l->extent==0) return -1;
                factor=1.0L-fabsl((long double)l->extent+(double)plane)/l->extent;
            } else continue;
        }
        unsigned target=(l->flags&2)?1:0;
        for (unsigned j=0;j<3;++j) {
            result[target][j]=(float)((long double)l->color[j]*factor+result[target][j]);
            if (!isfinite(result[target][j])) return -1;
        }
    }
    for (unsigned i=0;i<2;++i) for (unsigned j=0;j<3;++j) out[i][j]=result[i][j];
    return 0;
}

int messiah_light_evaluate(MessiahLight *lights,size_t count,uint32_t owner,
    const float position[3],float radius,const float matrix[12],float projection,
    size_t budget,MessiahLightWorkspace *workspace,float out[3]) {
    if ((!lights && count) || !position || !matrix || !workspace || !out ||
        (workspace->capacity && (!workspace->prepared || !workspace->indices)) ||
        !isfinite(radius)) return -1;
    if (count>budget) return -2;
    for (unsigned j=0;j<3;++j) if (!isfinite(position[j])) return -1;
    size_t selected=0;
    for (size_t i=0;i<count;++i) {
        MessiahLightBounds bounds={lights[i].owner,{0},lights[i].prepared.radius};
        if (!isfinite(bounds.radius)) return -1;
        for (unsigned j=0;j<3;++j) {
            bounds.position[j]=lights[i].position[j];
            if (!isfinite(bounds.position[j])) return -1;
        }
        if (!overlaps(&bounds,owner,position,radius)) continue;
        if (selected>=workspace->capacity) return -2;
        MessiahPreparedLight *prepared=&workspace->prepared[selected];
        *prepared=lights[i].prepared;
        if (messiah_light_project(lights[i].position,matrix,projection,&prepared->projected)) return -1;
        if ((prepared->flags&16) && messiah_light_spotlight(lights[i].direction,matrix,prepared)) return -1;
        workspace->indices[selected++]=i;
    }
    MessiahLightProjection point=workspace->point;
    if (messiah_light_project(position,matrix,projection,&point)) return -1;
    float accumulators[2][3]={{0}},result[3];
    int rc=messiah_light_accumulate(workspace->prepared,selected,&point,budget,accumulators);
    if (rc) return rc;
    for (unsigned j=0;j<3;++j) {
        result[j]=(float)((long double)accumulators[0][j]+accumulators[1][j]);
        if (result[j]<0) result[j]=0;
        if (result[j]>255) result[j]=255;
    }
    for (size_t i=0;i<selected;++i) lights[workspace->indices[i]].prepared=workspace->prepared[i];
    workspace->point=point;
    for (unsigned j=0;j<3;++j) out[j]=result[j];
    return 0;
}
