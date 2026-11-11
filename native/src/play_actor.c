/* OpenGL adapter; shared model/animation code has no graphics dependency. */
#include "play_actor.h"
#include "play_model.h"
#include "play_render.h"
#include <SDL_opengl.h>
#include <stdlib.h>
struct PlayActor {
  PlayModel *model;
  GLuint *textures;
  const MessiahModelMesh *mesh;
  PlayRender render;
};
void play_actor_destroy(PlayActor *a) {
  if (!a)
    return;
  if (a->model && a->textures)
    glDeleteTextures((GLsizei)play_model_view(a->model)->texture_count,
                     a->textures);
  play_render_destroy(&a->render);
  free(a->textures);
  play_model_destroy(a->model);
  free(a);
}
PlayActor *play_actor_create(const char *app, const float spawn[3]) {
  PlayActor *a = calloc(1, sizeof *a);
  if (!a)
    return NULL;
  a->model = play_model_create(app, spawn);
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
int play_actor_tick(PlayActor *a, float travel, int grounded, float velocity) {
  if (play_model_tick(a->model, travel, grounded, velocity)) return -1;
  return play_render_capture(&a->render,a->model,a->render.resets);
}
int play_actor_prepare(PlayActor *a, double alpha, PlayBounds *bounds) {
  if (play_render_sample(&a->render,alpha,&a->mesh) ||
      !a->mesh->point_count)
    return -1;
  for (unsigned k = 0; k < 3; ++k) {
    bounds->low[k] = bounds->high[k] = a->mesh->points[0].position[k];
    for (size_t i = 1; i < a->mesh->point_count; ++i) {
      double p = a->mesh->points[i].position[k];
      if (p < bounds->low[k])
        bounds->low[k] = p;
      if (p > bounds->high[k])
        bounds->high[k] = p;
    }
  }
  return 0;
}
int play_actor_draw(PlayActor *a) {
  const MessiahModelMesh *mesh = a->mesh;
  if (!mesh)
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
  return 0;
}

float play_actor_start_yaw(const PlayActor *a) {
  return a ? play_model_start_yaw(a->model) : 0;
}

int play_actor_sync(PlayActor *a, const float center[3], float yaw, unsigned resets) {
  if (!a || play_model_sync(a->model, center, yaw, resets)) return -1;
  return !a->render.current || a->render.resets!=resets ? play_render_capture(&a->render,a->model,resets) : 0;
}

int play_actor_air_step(PlayActor *a, int grounded, float velocity,
                       int pressed, int held, int moving, float *vertical_step) {
  return a ? play_model_air_step(a->model, grounded, velocity, pressed, held, moving, vertical_step) : -1;
}
int play_actor_movement_locked(const PlayActor *a) {
  return a && play_model_movement_locked(a->model);
}
