#ifndef MESSIAH_PLAY_CAMERA_H
#define MESSIAH_PLAY_CAMERA_H
#include "messiah_camera.h"
#include "messiah_action_animation.h"
typedef struct {
  float amplitude[3],offset[3],decay;
  int active;
} PlayCameraShake;
void play_camera_shake_tick(PlayCameraShake *,MessiahAnimationRandom *);
/* Prototype framing in world coordinates; angles in degrees, vertical FOV 50.
 * Fit uses 85% of each half viewport. Collision can override the desired fit.
 */
typedef struct {
  double low[3], high[3];
} PlayBounds;
typedef struct {
  double target[3], distance;
  unsigned resets;
  int ready;
} PlayCamera;
/* Scene coordinates use left-handed forward. At yaw180, looking +Z,
 * screen right is +X. Projection back still points towards the camera. */
void play_camera_axes(double yaw, double pitch, double right[3], double up[3], double back[3]);
/* Prototype follow filter. Reset counter changes snap after respawn; dt=0
 * freezes the filter. Caller stores collision-clamped distance after success. */
int play_camera_follow(PlayCamera *camera, const PlayBounds *bounds,
                       double yaw, double pitch, double aspect, double minimum,
                       double dt, unsigned resets, double target[3],
                       double *distance);
int play_camera_fit(const PlayBounds *bounds, double yaw, double pitch,
                    double aspect, double minimum_distance, double target[3],
                    double *distance);
/* Largest absolute projected coordinate of the bounds, 1 = viewport edge.
 * Infinity means some corner lies behind the near plane. */
double play_camera_extent(const PlayBounds *bounds, const double target[3],
                          double yaw, double pitch, double aspect,
                          double distance);
#endif
