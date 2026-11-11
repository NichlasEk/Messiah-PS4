#include "play_pad.h"
#include <math.h>
#include <string.h>
void play_stick(float a, float b, float *x, float *y) {
  float r = hypotf(a, b);
  if (r <= .18f) {
    *x = *y = 0;
    return;
  }
  float scale = (fminf(r, 1) - .18f) / (.82f * r);
  *x = a * scale;
  *y = b * scale;
}
static float axis(unsigned value) {
  return ((int)value - 128) / (value < 128 ? 128.0f : 127.0f);
}
void play_pad_sample(PlayPad *p, int connected, uint32_t buttons, unsigned lx,
                     unsigned ly, unsigned rx, unsigned ry) {
  if (!connected) {
    memset(p, 0, sizeof *p);
    return;
  }
  unsigned pressed = buttons & ~p->buttons;
  p->buttons = buttons;
  p->recenter = !!(pressed & PLAY_PAD_R3);
  p->jump = !!(pressed & PLAY_PAD_CROSS);
  p->reset = !!(pressed & PLAY_PAD_TRIANGLE);
  p->pause = !!(pressed & PLAY_PAD_OPTIONS);
  play_stick(axis(lx), axis(ly), &p->move_x, &p->move_y);
  play_stick(axis(rx), axis(ry), &p->look_x, &p->look_y);
}
