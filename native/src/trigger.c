#include "messiah_trigger.h"
#include <math.h>
int messiah_trigger_sphere_test(const float position[3],const float offset[3],
    uint16_t radius,const float center[3],float trigger_radius,uint8_t check,uint8_t *inside) {
    if (!position || !offset || !center || !inside || !isfinite(trigger_radius)) return -1;
    long double delta[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(position[i]) || !isfinite(offset[i]) || !isfinite(center[i])) return -1;
        delta[i]=((long double)position[i]-center[i])+offset[i];
    }
    long double sum=(long double)radius+trigger_radius;
    double radius_squared=(double)(sum*sum);
    double distance_squared=(double)((delta[1]*delta[1]+delta[2]*delta[2])+delta[0]*delta[0]);
    *inside=!check || radius_squared>distance_squared;return 0;
}

static long double plane_distance(const float point[3],const float plane[4]) {
    return (((long double)point[2]*plane[2]+(long double)point[1]*plane[1])+
        (long double)point[0]*plane[0])+plane[3];
}
int messiah_trigger_plane_test(const float position[3],const float previous[3],
    const float planes[5][4],uint8_t *crossed) {
    if (!position || !previous || !planes || !crossed) return -1;
    for (unsigned i=0;i<3;++i)
        if (!isfinite(position[i]) || !isfinite(previous[i])) return -1;
    for (unsigned i=0;i<5;++i) for (unsigned j=0;j<4;++j)
        if (!isfinite(planes[i][j])) return -1;
    uint8_t hit=plane_distance(position,planes[0])<=0 && plane_distance(previous,planes[0])>0;
    for (unsigned i=1;i<5 && hit;++i) hit=plane_distance(position,planes[i])<0;
    *crossed=hit;return 0;
}
