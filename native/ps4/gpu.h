#ifndef MESSIAH_SCENE_GPU_H
#define MESSIAH_SCENE_GPU_H
#include <stddef.h>
typedef struct {
  float position[4], uv[2];
} SceneVertex;
typedef struct SceneGpu SceneGpu;
typedef struct {
  unsigned width, height;
  const unsigned char *rgba;
  int linear_clamp;
} SceneTexture;
typedef struct {
  unsigned first, count, texture;
} SceneBatch;
SceneGpu *scene_gpu_create(size_t vertices, const SceneTexture *textures,
                           size_t texture_count);
void scene_gpu_draw(SceneGpu *, const SceneVertex *, size_t count,
                    const SceneBatch *batches, size_t batch_count);
void scene_gpu_capture(SceneGpu *, const char *path);
void scene_gpu_destroy(SceneGpu *);
#endif
