/* Renderer-independent prototype model and animation preparation. */
#include "play_model.h"
#include "messiah_actor.h"
#include "messiah_model_mesh.h"
#include "messiah_pose.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { PLAY_IDLE, PLAY_WALK, PLAY_AIR, PLAY_CLIPS };
static const char *clip_names[PLAY_CLIPS] = {"BOBNIDL1.SKE", "BWKCYC1P.XXX",
                                             "BJMPBPOS.SKE"};
typedef struct {
  MessiahAnimation animation;
  MessiahAnimationSequence sequence;
  float scale;
} PlayClip;
struct PlayModel {
  void *blobs[5];
  size_t sizes[5];
  MessiahModel *model;
  PlayClip clips[PLAY_CLIPS];
  float actor_scale, foot_height, *poses;
  PlayModelTexture *textures;
  int bounds_known;
  unsigned clip, previous_clip, previous_row, blend_ticks;
  double phase;
  unsigned state_ticks[PLAY_CLIPS], transitions;
};
static void *read_blob(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return NULL;
  }
  long n = ftell(f);
  if (n <= 0 || n > 256 * 1024 * 1024) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  void *p = malloc((size_t)n);
  if (!p || fread(p, 1, (size_t)n, f) != (size_t)n) {
    free(p);
    fclose(f);
    return NULL;
  }
  fclose(f);
  *size = (size_t)n;
  return p;
}

void play_model_destroy(PlayModel *a) {
  if (!a)
    return;
  if (a->textures && a->model)
    for (size_t i = 0; i < messiah_model_get(a->model)->texture_count; ++i)
      free((void *)a->textures[i].rgba);
  printf("play animations: idle_ticks=%u walk_ticks=%u air_ticks=%u "
         "transitions=%u\n",
         a->state_ticks[PLAY_IDLE], a->state_ticks[PLAY_WALK],
         a->state_ticks[PLAY_AIR], a->transitions);
  free(a->textures);
  free(a->poses);
  messiah_model_destroy(a->model);
  for (unsigned i = 0; i < 5; ++i)
    free(a->blobs[i]);
  free(a);
}
PlayModel *play_model_create(const char *app) {
  PlayModel *a = calloc(1, sizeof *a);
  if (!a)
    return NULL;
  const char *paths[] = {"pc/actors/bob/Mod/Test/bob.dcr",
                         "pc/actors/bob/Mod/Test/BOB.000max", "pc/anim.idx",
                         "pc/anim.dta", "Messiah.cmp"};
  for (unsigned i = 0; i < 5; ++i) {
    char path[4096];
    int n = snprintf(path, sizeof path, "%s/%s", app, paths[i]);
    if (n < 0 || (size_t)n >= sizeof path)
      goto fail;
    a->blobs[i] = read_blob(path, a->sizes + i);
    if (!a->blobs[i])
      goto fail;
  }
  MessiahActorModelSpec spec;
  MessiahAnimationArchive archive;
  if (messiah_actor_model_spec(a->blobs[4], a->sizes[4], 1439, &spec) ||
      messiah_model_create_cached(a->blobs[0], a->sizes[0], a->blobs[1],
                                  a->sizes[1], spec.resource_scale, 8, 0x40,
                                  spec.material_flags, 1000000, &a->model) ||
      messiah_animation_archive_open(&archive, a->blobs[2], a->sizes[2],
                                     a->blobs[3], a->sizes[3]))
    goto fail;
  MessiahActorCore core;
  MessiahCmpActor definition;
  if (messiah_actor_core_from_cmp(a->blobs[4], a->sizes[4], 1439, &definition,
                                  &core))
    goto fail;
  a->actor_scale = core.scale;
  printf("play Bob: actor_scale=%g resource_scale=%g\n", core.scale,
         spec.resource_scale);
  const MessiahModelView *v = messiah_model_get(a->model);
  float height;
  memcpy(&height, v->geometry + 8, 4);
  for (unsigned i = 0; i < PLAY_CLIPS; ++i) {
    char name[128];
    snprintf(name, sizeof name, "PC\\ACTORS\\BOB\\XXX\\%s", clip_names[i]);
    PlayClip *clip = a->clips + i;
    if (messiah_animation_find(&archive, name, &clip->animation) ||
        messiah_animation_sequence_open(&clip->sequence, &clip->animation, 1) ||
        messiah_pose_animation_scale(height, &clip->sequence, &clip->scale) ||
        !clip->sequence.field0 ||
        clip->sequence.sample_count != v->node_count ||
        clip->sequence.track_count < 2)
      goto fail;
    printf("play animation: %s rows=%u\n", clip_names[i],
           clip->sequence.field0);
  }
  a->poses = calloc(v->node_count * 12, sizeof(float));
  a->textures = calloc(v->texture_count, sizeof(PlayModelTexture));
  if (!a->poses || !a->textures)
    goto fail;

  for (size_t t = 0; t < v->texture_count; ++t) {
    const MessiahDcrMaterialTexture *tex = v->textures + t;
    size_t count = (size_t)tex->width * tex->height;
    if (!count || tex->pixel_offset > v->cache_size ||
        count > v->cache_size - tex->pixel_offset ||
        tex->palette_offset > v->cache_size ||
        v->cache_size - tex->palette_offset < 768)
      goto fail;
    uint32_t palette[256];
    if (messiah_dcr_palette_argb(v->cache + tex->palette_offset,
                                 v->cache_size - tex->palette_offset, 24,
                                 palette, 256))
      goto fail;
    uint8_t *rgb = malloc(count * 4);
    if (!rgb)
      goto fail;
    for (size_t i = 0; i < count; ++i) {
      uint32_t color = palette[v->cache[tex->pixel_offset + i]];
      rgb[i * 4] = (uint8_t)(color >> 16);
      rgb[i * 4 + 1] = (uint8_t)(color >> 8);
      rgb[i * 4 + 2] = (uint8_t)color;
      rgb[i * 4 + 3] = (uint8_t)(color >> 24);
      /* Original4268f0 quantizes RGB to555; upload40bd55 keys packed0.
       * RGB remains full precision in this diagnostic viewer. */
      if (messiah_model_color_key_enabled(v->material_flags, 0) &&
          !messiah_dcr_argb_rgb555(color))
        rgb[i * 4 + 3] = 0;
    }
    a->textures[t] = (PlayModelTexture){tex->width, tex->height, rgb};
  }

  return a;
fail:
  play_model_destroy(a);
  return NULL;
}
void play_model_tick(PlayModel *a, float travel, int grounded) {
  unsigned clip =
      !grounded ? PLAY_AIR : (travel > .05f ? PLAY_WALK : PLAY_IDLE);
  if (clip != a->clip) {
    a->previous_clip = a->clip;
    a->previous_row = (unsigned)a->phase;
    a->clip = clip;
    a->phase = 0;
    a->blend_ticks = 8;
    ++a->transitions;
  } else if (a->blend_ticks)
    --a->blend_ticks;
  unsigned rows = a->clips[clip].sequence.field0;
  /* Explicit prototype stride140 units, not recovered original timing. */
  a->phase += clip == PLAY_WALK ? travel * rows / 140 : .5;
  if (clip == PLAY_AIR)
    a->phase = fmin(a->phase, rows - 1);
  else
    a->phase = fmod(a->phase, rows);
  ++a->state_ticks[clip];
}
static int play_pose(PlayModel *a, unsigned clip, double phase, int blend) {
  const MessiahModelView *v = messiah_model_get(a->model);
  PlayClip *current = a->clips + clip, *previous = a->clips + a->previous_clip;
  MessiahPoseState state = {0};
  state.flags = 1;
  state.world[0] = state.world[4] = state.world[8] = 1;
  state.packed_frame = (uint32_t)(phase * 65536);
  state.second_frame = a->previous_row;
  state.blend = blend ? (float)a->blend_ticks / 8 : 0;
  return messiah_pose_evaluate(
      v->geometry + v->node_offset, v->geometry_size - v->node_offset,
      v->node_count, &current->sequence, 0, current->scale,
      blend && a->blend_ticks ? &previous->sequence : NULL, 0, previous->scale,
      NULL, 1024 * 1024, &state, a->poses, v->node_count * 12, NULL, 0);
}
const MessiahModelView *play_model_view(const PlayModel *a) {
  return a ? messiah_model_get(a->model) : NULL;
}
const PlayModelTexture *play_model_textures(const PlayModel *a) {
  return a ? a->textures : NULL;
}
int play_model_mesh(PlayModel *a, const float position[3], float yaw,
                    MessiahModelMesh **out) {
  if (!a || !position || !out || !isfinite(yaw))
    return -1;
  for (unsigned i = 0; i < 3; ++i)
    if (!isfinite(position[i]))
      return -1;
  const MessiahModelView *v = messiah_model_get(a->model);
  MessiahModelMesh *mesh = NULL;
  /* Stable floor anchor always comes from neutral idle, even when spawning in
   * air. */
  if (!a->bounds_known) {
    if (play_pose(a, PLAY_IDLE, 0, 0) ||
        messiah_model_mesh_create(a->model, a->poses, v->node_count, 1,
                                  16 * 1024 * 1024, &mesh))
      return -1;
    if (!mesh->point_count) {
      messiah_model_mesh_destroy(mesh);
      return -1;
    }
    a->foot_height = mesh->points[0].position[1] * a->actor_scale;
    for (size_t i = 1; i < mesh->point_count; ++i) {
      float y = mesh->points[i].position[1] * a->actor_scale;
      if (y < a->foot_height)
        a->foot_height = y;
    }
    a->bounds_known = 1;
    messiah_model_mesh_destroy(mesh);
    mesh = NULL;
    printf("play Bob: idle foot height=%g\n", a->foot_height);
  }
  int rc = play_pose(a, a->clip, a->phase, 1);
  if (rc) {
    fprintf(stderr, "play pose status=%d clip=%s\n", rc, clip_names[a->clip]);
    return -1;
  }
  rc = messiah_model_mesh_create(a->model, a->poses, v->node_count, 1,
                                 16 * 1024 * 1024, &mesh);
  if (rc) {
    fprintf(stderr, "play mesh status=%d\n", rc);
    return -1;
  }
  float angle = yaw * 0.017453292519943295f, c = cosf(angle), sn = sinf(angle);
  for (size_t i = 0; i < mesh->point_count; ++i) {
    float *p = mesh->points[i].position, x = p[0] * a->actor_scale,
          y = p[1] * a->actor_scale, z = p[2] * a->actor_scale;
    p[0] = position[0] + c * x + sn * z;
    p[1] = position[1] - a->foot_height + y;
    p[2] = position[2] - sn * x + c * z;
  }
  *out = mesh;
  return 0;
}
