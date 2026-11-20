#include "play_camera.h"
#include "play_motion.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  /* 493bf0 then 492280, seed (1,2,3), original ORGANIC door arguments. */
  PlayCameraShake shake={.active=1,.amplitude={0,10,0},.decay=.8f};
  MessiahAnimationRandom random={{1,2,3}};
  for (unsigned tick=0;tick<13;++tick) {
    play_camera_shake_tick(&shake,&random);
    assert(shake.active && shake.offset[0]==0 && shake.offset[2]==0);
    if (!tick) assert(shake.offset[1]==-10);
  }
  assert(shake.offset[1]==0x1.99994cp-2f && shake.amplitude[1]==0);
  play_camera_shake_tick(&shake,&random);
  assert(!shake.active);
  double right[3],up[3],back[3];
  play_camera_axes(180,0,right,up,back);
  assert(fabs(right[0]-1)<1e-12 && fabs(back[2]+1)<1e-12 && fabs(up[1]-1)<1e-12);
  for (unsigned yaw=0;yaw<360;yaw+=15) {
    play_camera_axes(yaw,25,right,up,back);
    double dot=0,length=0;
    for(unsigned k=0;k<3;++k){dot+=right[k]*back[k];length+=up[k]*up[k];}
    assert(fabs(dot)<1e-12 && fabs(length-1)<1e-12 && up[1]>0);
  }
  CollisionProbe probe = {.spawn = {10, 20, 30}, .position = {1, 2, 3},
                          .previous = {4, 5, 6}, .requested = {7, 8, 9}};
  PlayMotion motion = {.velocity = -200, .grounded = 1, .ticks = 42};
  play_reset(&probe, &motion);
  for (unsigned k = 0; k < 3; ++k) {
    assert(probe.position[k] == probe.spawn[k]);
    assert(probe.previous[k] == probe.spawn[k]);
    assert(probe.requested[k] == probe.spawn[k]);
  }
  assert(!motion.velocity && !motion.grounded && motion.resets == 1 &&
         motion.ticks == 42);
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
  PlayCamera follow = {0};
  assert(!play_camera_follow(&follow, &b, 180, 15, 1, 220,
                            1.0/60, 0, target, &d));
  double old_y = target[1];
  b.low[1] += 20; b.high[1] += 20;
  assert(!play_camera_follow(&follow, &b, 180, 15, 1, 220,
                            1.0/60, 0, target, &d));
  assert(target[1] > old_y && target[1] < old_y + 20);
  assert(play_camera_extent(&b, target, 180, 15, 1, d) <= .850001);
  double paused_y = target[1];
  assert(!play_camera_follow(&follow, &b, 180, 15, 1, 220,
                            0, 0, target, &d));
  assert(target[1] == paused_y);
  /* A respawn snaps instead of sweeping the camera across the level. */
  b.low[1] += 1000; b.high[1] += 1000;
  assert(!play_camera_follow(&follow, &b, 180, 15, 1, 220,
                            1.0/60, 1, target, &d));
  assert(target[1] == (b.low[1] + b.high[1])*.5);
  /* Changing silhouettes and orbit angles remain fitted despite follow lag. */
  for (unsigned i = 0; i < 360; ++i) {
    b.low[0] += 3; b.high[0] += 3;
    b.high[1] = b.low[1] + 150 + 100*sin(i*.1);
    assert(!play_camera_follow(&follow, &b, i, 30, .6, 60,
                              1.0/60, 1, target, &d));
    assert(play_camera_extent(&b, target, i, 30, .6, d) <= .850001);
  }
  b.low[0] = NAN;
  assert(play_camera_fit(&b, 0, 0, 1, 220, target, &d));
  puts("play camera projection: PASS");
  return 0;
}
