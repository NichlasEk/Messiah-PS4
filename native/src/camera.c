#include "messiah_camera.h"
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
