#ifndef MESSIAH_PLAY_MODEL_H
#define MESSIAH_PLAY_MODEL_H
#include "messiah_model_mesh.h"
typedef struct PlayModel PlayModel;
typedef struct {
  unsigned width, height;
  const unsigned char *rgba;
} PlayModelTexture;
/* Prototype animation scheduling, shared by graphics backends. */
PlayModel *play_model_create(const char *app);
void play_model_destroy(PlayModel *model);
void play_model_tick(PlayModel *model, float travel, int grounded);
const MessiahModelView *play_model_view(const PlayModel *model);
const PlayModelTexture *play_model_textures(const PlayModel *model);
/* Allocates posed mesh in world coordinates; caller destroys with
 * model_mesh_destroy. */
int play_model_mesh(PlayModel *model, const float position[3], float yaw,
                    MessiahModelMesh **mesh);
#endif
