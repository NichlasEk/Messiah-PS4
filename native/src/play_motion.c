/* Shared prototype locomotion, not original action/physics scheduling. */
#include "play_motion.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define PI 3.14159265358979323846
void probe_free(CollisionProbe *p) {
  free(p->scene.nodes);
  free(p->scene.stack);
  free(p->scene.candidates);
  free(p->object.nodes);
  free(p->object.stack);
  free(p->object.candidates);
  memset(p, 0, sizeof(*p));
}
int probe_workspace(CollisionProbe *p, const Messiah3dx *view) {
  size_t maximum = 0;
  for (uint32_t i = 0; i <= view->mesh_count; ++i) {
    const uint8_t *tree;
    size_t bytes, count, consumed;
    if (messiah_3dx_collision_tree(view, i, &tree, &bytes))
      return -1;
    int result =
        messiah_collision_tree_load(tree, bytes, NULL, 0, &count, &consumed);
    if (result != 0 && result != -2)
      return -1;
    if (count > maximum)
      maximum = count;
  }
  if (!maximum || maximum > 1000000)
    return -1;
  MessiahCollisionWorkspace *work[2] = {&p->scene, &p->object};
  for (unsigned i = 0; i < 2; ++i) {
    work[i]->nodes = calloc(maximum, sizeof(*work[i]->nodes));
    work[i]->stack = calloc(maximum, sizeof(*work[i]->stack));
    work[i]->candidates = calloc(maximum, sizeof(*work[i]->candidates));
    work[i]->node_capacity = work[i]->stack_capacity =
        work[i]->candidate_capacity = maximum;
    if (!work[i]->nodes || !work[i]->stack || !work[i]->candidates)
      goto fail;
  }
  p->config =
      (MessiahSceneMoveConfig){1, 0, 0, 1, 3, maximum, maximum, maximum};
  return 0;
fail:
  probe_free(p);
  return -1;
}
void play_reset(CollisionProbe *p, PlayMotion *motion) {
  memcpy(p->position, p->spawn, sizeof p->position);
  memcpy(p->previous, p->spawn, sizeof p->previous);
  memcpy(p->requested, p->spawn, sizeof p->requested);
  motion->velocity = 0;
  motion->grounded = 0;
  ++motion->resets;
}
int play_step(CollisionProbe *p, const Messiah3dx *view, PlayMotion *motion,
              double yaw, float forward, float side, int jump) {
  return play_step_air(p,view,motion,yaw,forward,side,jump,NULL);
}
int play_step_air(CollisionProbe *p, const Messiah3dx *view, PlayMotion *motion,
              double yaw, float forward, float side, int jump, const float *vertical_step) {
  if (vertical_step && (!isfinite(*vertical_step) || !isfinite(*vertical_step * 60))) return -1;
  PlayMotion next = *motion;
  float vx =
      (float)(-cos(yaw * PI / 180) * side - sin(yaw * PI / 180) * forward);
  float vz =
      (float)(sin(yaw * PI / 180) * side - cos(yaw * PI / 180) * forward);
  float length = sqrtf(vx * vx + vz * vz);
  if (length > 1) {
    vx /= length;
    vz /= length;
  }
  if (length > .01f)
    next.yaw = 180 + atan2f(vx, vz) * 180 / (float)PI;
  if (jump && next.grounded) {
    next.velocity = 260;
    next.grounded = 0;
    ++next.jumps;
  }
  if (vertical_step) next.velocity = *vertical_step * 60;
  else next.velocity -= 600.0f / 60;
  MessiahCollisionMove move = {0};
  memcpy(move.sweep.start, p->position, 12);
  memcpy(move.sweep.end, p->position, 12);
  move.sweep.end[0] += vx * 180 / 60;
  move.sweep.end[2] += vz * 180 / 60;
  move.sweep.end[1] += next.velocity / 60;
  move.sweep.radius = 30;
  int rc = messiah_scene_move(view, &p->config, &p->scene, &p->object, &move);
  if (rc)
    return rc;
  int grounded =
      move.contacts && move.sweep.normal[1] > .55f && next.velocity <= 0;
  if (next.velocity <= 0) {
    MessiahCollisionMove floor = {0};
    MessiahSceneMoveConfig ray = p->config;
    ray.mode = 0;
    ray.iterations = 1;
    memcpy(floor.sweep.start, move.position, 12);
    memcpy(floor.sweep.end, move.position, 12);
    floor.sweep.end[1] -= 34;
    rc = messiah_scene_move(view, &ray, &p->scene, &p->object, &floor);
    if (rc)
      return rc;
    if (floor.contacts && floor.sweep.normal[1] > .55f) {
      grounded = 1;
      move.position[1] = floor.position[1] + 30;
    }
  }
  if (grounded) {
    if (!next.grounded)
      ++next.landings;
    next.velocity = 0;
  } else if (move.contacts && move.sweep.normal[1] < -.55f && next.velocity > 0)
    next.velocity = 0;
  next.grounded = grounded;
  ++next.ticks;
  memcpy(p->position, move.position, 12);
  ++p->moves;
  p->contacts += move.contacts;
  if (p->position[1] < p->spawn[1] - 1500) {
    play_reset(p, &next);
  }
  *motion = next;
  return 0;
}
int play_camera_distance(CollisionProbe *p, const Messiah3dx *view,
                         const double target[3], double yaw, double pitch,
                         double requested, double *distance) {
  MessiahCollisionMove move = {0};
  double y = yaw * PI / 180, x = pitch * PI / 180;
  double offset[3] = {sin(y) * cos(x), sin(x), cos(y) * cos(x)};
  for (unsigned i = 0; i < 3; ++i) {
    move.sweep.start[i] = (float)target[i];
    move.sweep.end[i] = (float)(target[i] + offset[i] * requested);
  }
  move.sweep.radius = 8;
  int rc = messiah_scene_move(view, &p->config, &p->scene, &p->object, &move);
  if (rc)
    return rc;
  /* Project the hit onto the intended camera ray, preventing slide around a
   * wall. */
  double d = 0;
  for (unsigned i = 0; i < 3; ++i)
    d += (move.position[i] - target[i]) * offset[i];
  *distance = fmax(1, fmin(requested, d));
  return 0;
}
