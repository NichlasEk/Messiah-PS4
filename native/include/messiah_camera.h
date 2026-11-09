#ifndef MESSIAH_CAMERA_H
#define MESSIAH_CAMERA_H
#include <stdint.h>
/* Script-visible camera properties on the shared update context (5ce300),
 * separate from an actor. Zero initialization marks properties unavailable;
 * it does not assert original camera defaults or create a view transform. */
typedef struct {
    float ground_clearance;
    uint32_t valid;
} MessiahCameraState;
enum { MESSIAH_CAMERA_GROUND_CLEARANCE=1 };
/* Original type38 writes a float without clamping, including nonfinite values. */
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value);
#endif
