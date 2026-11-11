#include "play_pad.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void) {
  PlayPad p = {0};
  play_pad_sample(&p, 1, 0, 128, 128, 128, 128);
  assert(!p.move_x && !p.move_y && !p.look_x && !p.look_y);
  play_pad_sample(&p, 1, 0, 140, 116, 128, 128);
  assert(!p.move_x && !p.move_y);
  /* Radial threshold includes both axes; neither axis alone exceeds 18%. */
  play_pad_sample(&p, 1, 0, 148, 148, 0, 128);
  assert(p.move_x > 0 && p.move_y > 0 && p.look_x == -1);
  play_pad_sample(&p, 1, PLAY_PAD_CROSS | PLAY_PAD_TRIANGLE | PLAY_PAD_OPTIONS | PLAY_PAD_R3,
                  255, 0, 255, 255);
  assert(p.jump && p.reset && p.pause && p.recenter);
  assert(p.move_x > 0 && p.move_y < 0 &&
         fabsf(hypotf(p.move_x, p.move_y) - 1) < .00001f);
  assert(fabsf(hypotf(p.look_x, p.look_y) - 1) < .00001f);
  play_pad_sample(&p, 1, p.buttons, 128, 128, 128, 128);
  assert(!p.jump && !p.reset && !p.pause && !p.recenter);
  play_pad_sample(&p, 0, ~0u, 255, 255, 255, 255);
  assert(!p.buttons && !p.jump && !p.pause && !p.reset && !p.move_x &&
         !p.look_y);
  play_pad_sample(&p, 1, 0, 128, 128, 128, 128);
  play_pad_sample(&p, 1, PLAY_PAD_CROSS, 128, 128, 128, 128);
  assert(p.jump);
  play_pad_sample(&p, 1, 0, 128, 128, 128, 128);
  assert(!p.jump);
  play_pad_sample(&p, 1, PLAY_PAD_CROSS, 128, 128, 128, 128);
  assert(p.jump);
  puts("native pad samples: PASS");
  return 0;
}
