#ifndef MESSIAH_PLAY_MOTION_H
#define MESSIAH_PLAY_MOTION_H
#include "messiah_scene_collision.h"
typedef struct {
  MessiahCollisionWorkspace scene, object;
  MessiahSceneMoveConfig config;
  float spawn[3], position[3], requested[3], previous[3];
  unsigned moves, contacts;
  int ready, active;
} CollisionProbe;

typedef struct {
  float velocity, yaw;
  int grounded;
  unsigned ticks, jumps, landings, resets;
} PlayMotion;
/* Reset all motion query positions together; retain diagnostic counters. */
void play_reset(CollisionProbe *p, PlayMotion *motion);
/* Owns scene/object scratch arrays; free after all movement queries. */
void probe_free(CollisionProbe *p);
int probe_workspace(CollisionProbe *p, const Messiah3dx *view);
/* One prototype 1/60-second tick, yaw in degrees. Commits position/motion
 * only on success. Does not implement original actor/action scheduling. */
int play_step(CollisionProbe *p, const Messiah3dx *view, PlayMotion *motion,
              double yaw, float forward, float side, int jump);
/* Optional script displacement replaces vertical gravity for this tick and
 * passes through the same sphere sweep, ceiling stop and ground probe. */
int play_step_air(CollisionProbe *p, const Messiah3dx *view, PlayMotion *motion,
              double yaw, float forward, float side, int jump, const float *vertical_step);
/* Angles in degrees; clamps camera distance against serialized scene geometry. */
int play_camera_distance(CollisionProbe *p, const Messiah3dx *view,
                         const double target[3], double yaw, double pitch,
                         double requested, double *distance);
#endif
