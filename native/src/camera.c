#include "messiah_camera.h"
#include "messiah_pose.h"
#include <math.h>
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value) {
    if (!camera) return -1;
    camera->ground_clearance=value;
    camera->valid|=MESSIAH_CAMERA_GROUND_CLEARANCE;
    return 0;
}

int messiah_camera_pair(MessiahCameraState *camera,MessiahCameraControls *controls,
    uint8_t type,float distance,float angle) {
    if (!camera || !controls || (type!=15 && type!=16)) return -1;
    if (type==15) {
        camera->distance=distance;camera->angle=angle;camera->valid|=MESSIAH_CAMERA_PAIR;
        if (!controls->interpolate) {
            camera->current_distance=distance;camera->current_angle=angle;
            camera->valid|=MESSIAH_CAMERA_CURRENT_PAIR;
        }
        /* Original x87 unordered comparison sets ZF, following the zero path. */
        if (controls->override_enabled && controls->override_distance==controls->override_distance &&
            controls->override_distance!=0) controls->override_distance=distance;
    } else {
        camera->target_distance=distance;camera->target_angle=angle;camera->valid|=MESSIAH_CAMERA_TARGET_PAIR;
        if (!controls->interpolate) {
            camera->current_target_distance=distance;camera->current_target_angle=angle;
            camera->valid|=MESSIAH_CAMERA_CURRENT_TARGET_PAIR;
        }
    }
    return 0;
}


/* Original420040/4200d0 intermediates round only at vector stores. */
static void camera_normalize(float v[3]) {
    long double x=v[0],y=v[1],z=v[2],sum=(z*z+y*y)+x*x;
    if (sum==0) return;
    long double inverse=1.0L/sqrtl(sum);
    v[0]=(float)(x*inverse);v[1]=(float)(y*inverse);v[2]=(float)(z*inverse);
}
static void camera_cross(const float a[3],const float b[3],float out[3]) {
    out[0]=(float)((long double)b[2]*a[1]-(long double)a[2]*b[1]);
    out[1]=(float)((long double)a[2]*b[0]-(long double)b[2]*a[0]);
    out[2]=(float)((long double)b[1]*a[0]-(long double)a[1]*b[0]);
}
int messiah_camera_view(const float origin[3],const float target[3],
    const float up[3],float view[12]) {
    if (!origin || !target || !up || !view) return -1;
    float forward[3],side[3],vertical[3],rotation[12]={0};
    float translation[12]={1,0,0,0,1,0,0,0,1,0,0,0};
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(origin[i]) || !isfinite(target[i]) || !isfinite(up[i])) return -1;
        forward[i]=(float)((long double)target[i]-origin[i]);
        if (!isfinite(forward[i])) return -1;
        translation[9+i]=-origin[i];
    }
    camera_normalize(forward);
    camera_cross(forward,up,side);camera_normalize(side);
    camera_cross(forward,side,vertical);
    for (unsigned i=0;i<3;++i) {
        rotation[3*i]=side[i];rotation[3*i+1]=vertical[i];rotation[3*i+2]=forward[i];
    }
    return messiah_pose_compose(translation,rotation,view);
}
