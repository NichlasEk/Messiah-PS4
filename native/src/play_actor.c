/* OpenGL adapter; shared model/animation code has no graphics dependency. */
#include "play_actor.h"
#include "play_model.h"
#include <SDL_opengl.h>
#include <stdlib.h>
struct PlayActor {
  PlayModel *model;
  GLuint *textures;
};
void play_actor_destroy(PlayActor *a) {
  if (!a)
    return;
  if (a->model && a->textures)
    glDeleteTextures((GLsizei)play_model_view(a->model)->texture_count,
                     a->textures);
  free(a->textures);
  play_model_destroy(a->model);
  free(a);
}
PlayActor *play_actor_create(const char *app) {
  PlayActor *a = calloc(1, sizeof *a);
  if (!a)
    return NULL;
  a->model = play_model_create(app);
  if (!a->model)
    goto fail;
  const MessiahModelView *v = play_model_view(a->model);
  const PlayModelTexture *textures = play_model_textures(a->model);
  a->textures = calloc(v->texture_count, sizeof *a->textures);
  if (!a->textures)
    goto fail;
  glGenTextures((GLsizei)v->texture_count, a->textures);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (size_t i = 0; i < v->texture_count; ++i) {
    glBindTexture(GL_TEXTURE_2D, a->textures[i]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, textures[i].width,
                 textures[i].height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 textures[i].rgba);
  }
  return a;
fail:
  play_actor_destroy(a);
  return NULL;
}
void play_actor_tick(PlayActor *a, float travel, int grounded) {
  play_model_tick(a->model, travel, grounded);
}
int play_actor_draw(PlayActor *a, const float position[3], float yaw,
                    unsigned tick) {
  (void)tick;
  MessiahModelMesh *mesh = NULL;
  if (play_model_mesh(a->model, position, yaw, &mesh))
    return -1;
  const MessiahModelView *v = play_model_view(a->model);
  const PlayModelTexture *textures = play_model_textures(a->model);
  glEnable(GL_ALPHA_TEST);
  glAlphaFunc(GL_GREATER, .5f);
  glColor3f(1, 1, 1);
  for (size_t part = 0; part < v->part_count; ++part) {
    unsigned t = v->parts[part].texture;
    if (t >= v->texture_count) {
      glDisable(GL_ALPHA_TEST);
      messiah_model_mesh_destroy(mesh);
      return -1;
    }
    glBindTexture(GL_TEXTURE_2D, a->textures[t]);
    glBegin(GL_TRIANGLES);
    for (size_t i = 0; i < mesh->triangle_count; ++i)
      if (mesh->triangles[i].part == part)
        for (unsigned j = 0; j < 3; ++j) {
          const MessiahSkinPoint *p =
              mesh->points + mesh->triangles[i].index[j];
          glTexCoord2f(p->uv[0] / textures[t].width,
                       p->uv[1] / textures[t].height);
          glVertex3fv(p->position);
        }
    glEnd();
  }
  glDisable(GL_ALPHA_TEST);
  messiah_model_mesh_destroy(mesh);
  return 0;
}
