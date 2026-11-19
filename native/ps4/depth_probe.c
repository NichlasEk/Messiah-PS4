#include "gpu.h"
#include <stdio.h>
int scene_gpu_depth_check(const char *capture,int moved) {
  const unsigned char red[4] = {255, 0, 0, 255}, blue[4] = {0, 0, 255, 255};
  const SceneTexture textures[2] = {{1, 1, red, 0}, {1, 1, blue, 0}};
  SceneVertex vertices[6] = {
      {{-.8f, -.8f, .2f, 1}, {.5f, .5f}}, {{.8f, -.8f, .2f, 1}, {.5f, .5f}},
      {{0, .8f, .2f, 1}, {.5f, .5f}},     {{-.4f, -.4f, .8f, 1}, {.5f, .5f}},
      {{.4f, -.4f, .8f, 1}, {.5f, .5f}},  {{0, .4f, .8f, 1}, {.5f, .5f}}};
  SceneBatch batches[2] = {{0, 3, 1}, {3, 3, 0}};
  SceneGpu *gpu = scene_gpu_create(moved?3:6, textures, 2);
  if (!gpu)
    return 1;
  if (moved) {
    /* Paint the center of every presentation image. Later frames must erase
     * both its blue fragment and its near depth before drawing again. */
    for (unsigned i=0;i<8;++i)
      scene_gpu_draw(gpu,vertices,3,batches,1);
    /* Append and change a resident material after the first submission.
     * The far triangle must use its new red pixels in the larger buffer. */
    unsigned material;
    if (scene_gpu_add_textures(gpu,textures+1,1,&material)) return 1;
    batches[1].texture=material;
    scene_gpu_draw(gpu,vertices,6,batches,2);
    if (scene_gpu_update_texture(gpu,material,red)) return 1;
    for (size_t i=0;i<3;++i) {
      vertices[i].position[0]=vertices[i].position[0]*.25f+.65f;
      vertices[i].position[1]*=.25f;
    }
  }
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
