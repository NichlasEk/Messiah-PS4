#include "messiah_light.h"
#include <math.h>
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
