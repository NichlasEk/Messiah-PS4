#include "gpu.h"
#include <stdio.h>
int scene_gpu_depth_check(const char *capture) {
  const unsigned char red[4] = {255, 0, 0, 255}, blue[4] = {0, 0, 255, 255};
  const SceneTexture textures[2] = {{1, 1, red, 0}, {1, 1, blue, 0}};
  SceneVertex vertices[6] = {
      {{-.8f, -.8f, .2f, 1}, {.5f, .5f}}, {{.8f, -.8f, .2f, 1}, {.5f, .5f}},
      {{0, .8f, .2f, 1}, {.5f, .5f}},     {{-.4f, -.4f, .8f, 1}, {.5f, .5f}},
      {{.4f, -.4f, .8f, 1}, {.5f, .5f}},  {{0, .4f, .8f, 1}, {.5f, .5f}}};
  const SceneBatch batches[2] = {{0, 3, 1}, {3, 3, 0}};
  SceneGpu *gpu = scene_gpu_create(6, textures, 2);
  if (!gpu)
    return 1;
#ifdef __PS4__
  (void)capture;
  for (unsigned frame = 0;; ++frame) {
    scene_gpu_draw(gpu, vertices, 6, batches, 2);
    if (frame % 60 == 0)
      printf("Depth probe frame %u: expected BLUE\n", frame);
  }
#else
  if (!capture) {
    scene_gpu_destroy(gpu);
    return 2;
  }
  scene_gpu_draw(gpu, vertices, 6, batches, 2);
  scene_gpu_capture(gpu, capture);
  scene_gpu_destroy(gpu);
  return 0;
#endif
}
