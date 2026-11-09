#ifndef MESSIAH_CAMERA_H
#define MESSIAH_CAMERA_H
#include <stdint.h>
/* Script-visible camera properties on the shared update context (5ce300),
 * separate from an actor. Zero initialization marks properties unavailable;
 * it does not assert original camera defaults or create a view transform. */
typedef struct {
    float ground_clearance;
    uint32_t valid;
    float distance,angle,current_distance,current_angle;
    float target_distance,target_angle,current_target_distance,current_target_angle;
} MessiahCameraState;
enum { MESSIAH_CAMERA_GROUND_CLEARANCE=1, MESSIAH_CAMERA_PAIR=2,
    MESSIAH_CAMERA_CURRENT_PAIR=4, MESSIAH_CAMERA_TARGET_PAIR=8,
    MESSIAH_CAMERA_CURRENT_TARGET_PAIR=16 };
/* Explicit original global controls:4f89d8,7fdd80,7fdb18. These are not inferred
 * from camera fields; the eventual frame/input host owns them. */
typedef struct {
    uint8_t interpolate;
    uint32_t override_enabled;
    float override_distance;
} MessiahCameraControls;
/* Original type38 writes a float without clamping, including nonfinite values. */
int messiah_camera_ground_clearance(MessiahCameraState *camera,float value);
/* Type15 Camera / type16 Target. Writes desired pair, also current pair when
 * interpolation is disabled. Camera updates enabled nonzero ordered override.
 * No smoothing step or view transform is performed here. */
int messiah_camera_pair(MessiahCameraState *camera,MessiahCameraControls *controls,
    uint8_t type,float distance,float angle);
#endif
