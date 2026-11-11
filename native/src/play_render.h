#ifndef MESSIAH_PLAY_RENDER_H
#define MESSIAH_PLAY_RENDER_H
#include "play_model.h"
/* Presentation-only mesh history. Capture once per simulation tick; sample
 * between ticks without advancing scripts/poses or changing collision state. */
typedef struct {
  MessiahModelMesh *previous, *current, *sample;
  unsigned resets;
} PlayRender;
int play_render_capture(PlayRender *render, PlayModel *model, unsigned resets);
/* alpha in [0,1], previous -> current. Borrowed until capture/sample/destroy.
 * A reset discards history, so respawn never interpolates across the scene. */
int play_render_sample(PlayRender *render, double alpha, const MessiahModelMesh **mesh);
void play_render_destroy(PlayRender *render);
#endif
