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
