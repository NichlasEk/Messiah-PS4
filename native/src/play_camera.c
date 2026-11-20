#include "play_camera.h"
#include <math.h>
/* Original 492280 samples only nonzero axes. The final sampled offset remains
 * visible until the following tick disables the effect. */
void play_camera_shake_tick(PlayCameraShake *shake,MessiahAnimationRandom *random) {
  if (!shake->active) return;
  if (!shake->amplitude[0] && !shake->amplitude[1] && !shake->amplitude[2]) {
    shake->active=0;
    return;
  }
  for (unsigned i=0;i<3;++i) {
    float a=shake->amplitude[i];
    if (a==0) continue;
    shake->offset[i]=(float)((2.0L*0x1.0002p-15L*messiah_animation_random_next(random)-1)*a);
    shake->amplitude[i]=fmaxf(0,a-shake->decay);
  }
}

#define RAD 0.017453292519943295
void play_camera_axes(double yaw, double pitch, double right[3], double up[3],
                 double back[3]) {
  yaw *= RAD;
  pitch *= RAD;
  right[0] = -cos(yaw);
  right[1] = 0;
  right[2] = sin(yaw);
  back[0] = sin(yaw) * cos(pitch);
  back[1] = sin(pitch);
  back[2] = cos(yaw) * cos(pitch);
  up[0] = -back[1] * right[2];
  up[1] = back[0] * right[2] - back[2] * right[0];
  up[2] = back[1] * right[0];
}
static void corner(const PlayBounds *b, unsigned n, const double target[3],
                   const double right[3], const double up[3],
                   const double back[3], double *x, double *y, double *z) {
  *x = *y = *z = 0;
  for (unsigned k = 0; k < 3; ++k) {
    double d = ((n & (1u << k)) ? b->high[k] : b->low[k]) - target[k];
    *x += d * right[k];
    *y += d * up[k];
    *z += d * back[k];
  }
}
int play_camera_fit(const PlayBounds *b, double yaw, double pitch,
                    double aspect, double minimum, double target[3],
                    double *distance) {
  if (!b || !target || !distance || !isfinite(yaw) || !isfinite(pitch) ||
      !isfinite(aspect) || aspect <= 0 || !isfinite(minimum) || minimum < 1)
    return -1;
  for (unsigned k = 0; k < 3; ++k) {
    if (!isfinite(b->low[k]) || !isfinite(b->high[k]) || b->low[k] > b->high[k])
      return -1;
  }
  for (unsigned k = 0; k < 3; ++k)
    target[k] = (b->low[k] + b->high[k]) * .5;
  double right[3], up[3], back[3], d = minimum, t = tan(25 * RAD) * .85;
  play_camera_axes(yaw, pitch, right, up, back);
  for (unsigned n = 0; n < 8; ++n) {
    double x, y, z;
    corner(b, n, target, right, up, back, &x, &y, &z);
    d = fmax(d, z + fmax(1, fmax(fabs(x) / (t * aspect), fabs(y) / t)));
  }
  *distance = d;
  return 0;
}
int play_camera_follow(PlayCamera *camera, const PlayBounds *b,
                       double yaw, double pitch, double aspect, double minimum,
                       double dt, unsigned resets, double target[3],
                       double *distance) {
  double desired[3], fit;
  if (!camera || !target || !distance || !isfinite(dt) || dt < 0 ||
      play_camera_fit(b, yaw, pitch, aspect, minimum, desired, &fit))
    return -1;
  PlayCamera next = *camera;
  int snap = !next.ready || resets != next.resets;
  double alpha = -expm1(-12 * fmin(dt, .1));
  for (unsigned k = 0; k < 3; ++k) {
    next.target[k] = snap ? desired[k] : next.target[k] +
        alpha * (desired[k] - next.target[k]);
    /* Bound follow lag even after a stalled frame or a large pose change. */
    next.target[k] = fmax(desired[k] - 30,
                         fmin(desired[k] + 30, next.target[k]));
  }
  double right[3], up[3], back[3], required = minimum;
  double t = tan(25 * RAD) * .85;
  play_camera_axes(yaw, pitch, right, up, back);
  for (unsigned n = 0; n < 8; ++n) {
    double x, y, z;
    corner(b, n, next.target, right, up, back, &x, &y, &z);
    required = fmax(required, z + fmax(1, fmax(fabs(x)/(t*aspect), fabs(y)/t)));
  }
  /* Expand immediately to keep the wings in frame, ease back after landing.
   * Scene collision is applied afterwards and always wins. */
  next.distance = snap ? required : fmax(required,
      next.distance + alpha * (required - next.distance));
  next.ready = 1;
  next.resets = resets;
  *camera = next;
  for (unsigned k = 0; k < 3; ++k) target[k] = next.target[k];
  *distance = next.distance;
  return 0;
}
double play_camera_extent(const PlayBounds *b, const double target[3],
                          double yaw, double pitch, double aspect,
                          double distance) {
  double right[3], up[3], back[3], extent = 0, t = tan(25 * RAD);
  play_camera_axes(yaw, pitch, right, up, back);
  for (unsigned n = 0; n < 8; ++n) {
    double x, y, z;
    corner(b, n, target, right, up, back, &x, &y, &z);
    double depth = distance - z;
    if (depth < 1)
      return INFINITY;
    extent = fmax(extent,
                  fmax(fabs(x) / (depth * t * aspect), fabs(y) / (depth * t)));
  }
  return extent;
}
