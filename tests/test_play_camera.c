#include "play_camera.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  /* A tall airborne pose, off-origin and with large wings, across orbit angles
   * and both portrait and widescreen viewports. Check resulting projection. */
  PlayBounds b = {{-620, 80, 6450}, {-520, 380, 6530}};
  double target[3], d;
  for (int yaw = 0; yaw < 360; yaw += 15)
    for (int pitch = -70; pitch <= 80; pitch += 10)
      for (int a = 0; a < 3; ++a) {
        double aspect = a == 0 ? .6 : a == 1 ? 16.0 / 9 : 3;
        assert(!play_camera_fit(&b, yaw, pitch, aspect, 220, target, &d));
        assert(d >= 220);
        double extent = play_camera_extent(&b, target, yaw, pitch, aspect, d);
        assert(isfinite(extent) && extent <= .850001);
      }
  assert(!play_camera_fit(&b, 180, 15, 16.0 / 9, 220, target, &d));
  assert(play_camera_extent(&b, target, 180, 15, 16.0 / 9, 10) > 1);
  assert(play_camera_fit(&b, 0, 0, 0, 220, target, &d));
  b.low[0] = NAN;
  assert(play_camera_fit(&b, 0, 0, 1, 220, target, &d));
  puts("play camera projection: PASS");
  return 0;
}
