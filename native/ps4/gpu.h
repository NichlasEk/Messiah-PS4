#ifndef MESSIAH_SCENE_GPU_H
#define MESSIAH_SCENE_GPU_H
#include <stddef.h>
typedef struct {float position[4],color[4];} SceneVertex;
typedef struct SceneGpu SceneGpu;
SceneGpu *scene_gpu_create(size_t vertices);
void scene_gpu_draw(SceneGpu *,const SceneVertex *,size_t count);
void scene_gpu_capture(SceneGpu *,const char *path);
void scene_gpu_destroy(SceneGpu *);
#endif
