#ifndef MESSIAH_PLAY_PAD_H
#define MESSIAH_PLAY_PAD_H
#include <stdint.h>
/* Native ScePad button values; no SDK or SDL dependency. */
enum {
  PLAY_PAD_R3 = 0x0004,
  PLAY_PAD_OPTIONS = 0x0008,
  PLAY_PAD_TRIANGLE = 0x1000,
  PLAY_PAD_CROSS = 0x4000
};
typedef struct {
  float move_x, move_y, look_x, look_y;
  unsigned buttons;
  int jump, reset, pause, recenter;
} PlayPad;
void play_stick(float raw_x, float raw_y, float *x, float *y);
/* One sampled frame. Failed reads are passed as connected=0. Edges are outputs
 * for this sample; the simulation owns any pending jump until its next tick. */
void play_pad_sample(PlayPad *pad, int connected, uint32_t buttons, unsigned lx,
                     unsigned ly, unsigned rx, unsigned ry);
#endif
