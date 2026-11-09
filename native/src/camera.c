#include "messiah_camera.h"
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value) {
    if (!camera) return -1;
    camera->ground_clearance=value;
    camera->valid|=MESSIAH_CAMERA_GROUND_CLEARANCE;
    return 0;
}
