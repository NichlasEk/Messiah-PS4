/* Renderer-independent prototype model and animation preparation. */
#include "play_model.h"
#include "play_startup.h"
#include "play_landing.h"
#include "messiah_actor.h"
#include "messiah_model_mesh.h"
#include "messiah_pose.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { PLAY_IDLE, PLAY_WALK, PLAY_AIR, PLAY_FALL, PLAY_LAND, PLAY_FLAP, PLAY_GLIDE, PLAY_CLIPS };
/* Original aaid.hxx. Selection eligibility remains prototype locomotion policy. */
static const uint16_t action_ids[PLAY_CLIPS] = {534, 553, 572, 580, 588, 579, 578};
struct PlayModel {
  void *blobs[5];
  size_t sizes[5];
  MessiahModel *model;
  PlayStartup startup;
  MessiahWorldActors *world;
  uint64_t player;
  MessiahAnimationArchive archive;
  MessiahAnimationRandom random;
  MessiahCmpAction *actions;
  size_t action_count;
  const MessiahActionAnimationGroup *neutral;
  float actor_scale, foot_height;
  unsigned reset_serial;
  int placement_ready;
  PlayModelTexture *textures;
  int bounds_known;
  unsigned clip;
  PlayLanding *landing;
  int landing_done;
  unsigned flight, held_ticks, released_ticks, scripted_air;
  unsigned brief_ground_loss;
  float flap_strength, downward_pull, jump_counter;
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
         "land_ticks=%u transitions=%u flap_ticks=%u glide_ticks=%u\n",
         a->state_ticks[PLAY_IDLE], a->state_ticks[PLAY_WALK],
         a->state_ticks[PLAY_AIR] + a->state_ticks[PLAY_FALL], a->state_ticks[PLAY_LAND], a->transitions,
         a->state_ticks[PLAY_FLAP], a->state_ticks[PLAY_GLIDE]);
  const MessiahWorldActor *player = play_model_player(a);
  if (player && a->placement_ready)
    printf("play world live: position=%g,%g,%g pose_nodes=%zu frame=%u resets=%u\n",
           player->position.positions[0][0], player->position.positions[0][1],
           player->position.positions[0][2], player->pose_count,
           player->pose.packed_frame, a->reset_serial);
  free(a->textures);
  free(a->actions);
  play_landing_destroy(a->landing);
  messiah_world_actors_destroy(a->world);
  messiah_model_destroy(a->model);
  for (unsigned i = 0; i < 5; ++i)
    free(a->blobs[i]);
  free(a);
}
PlayModel *play_model_create(const char *app, const float spawn[3]) {
  if (!app || !spawn) return NULL;
  for (unsigned i = 0; i < 3; ++i)
    if (!isfinite(spawn[i])) return NULL;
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
  if (play_startup_request(a->blobs[4], a->sizes[4], &a->startup) ||
      a->startup.actor_id != 1439 || a->startup.angles[0] != 0 ||
      a->startup.angles[2] != 0) {
    fprintf(stderr, "play: unsupported City1 startup request (Bob-only prototype)\n");
    goto fail;
  }
  printf("play startup: subroutine=2069 actor=%d angles=%g,%g,%g offset=%zu prefix_operations=%zu; InitActor captured, mission pending\n",
         a->startup.actor_id, a->startup.angles[0], a->startup.angles[1],
         a->startup.angles[2], a->startup.operation_offset, a->startup.prefix_operations);
  MessiahActorModelSpec spec;
  MessiahAnimationArchive archive;
  if (messiah_actor_model_spec(a->blobs[4], a->sizes[4], a->startup.actor_id, &spec) ||
      messiah_model_create_cached(a->blobs[0], a->sizes[0], a->blobs[1],
                                  a->sizes[1], spec.resource_scale, 8, 0x40,
                                  spec.material_flags, 1000000, &a->model) ||
      messiah_animation_archive_open(&archive, a->blobs[2], a->sizes[2],
                                     a->blobs[3], a->sizes[3]))
    goto fail;
  if (messiah_world_actors_create(1, 1024 * 1024, &a->world) ||
      messiah_world_actor_spawn_parented(a->world, a->blobs[4], a->sizes[4],
        a->startup.actor_id, a->model, 0, 1, 0, spawn, 0, NULL,
        a->startup.angles, 16 * 1024 * 1024, &a->player)) goto fail;
  MessiahWorldActor *player = messiah_world_actor_get(a->world, a->player);
  /* Original445813/445af9 selects only with no player and header180 bit2 clear.
   * A fresh private registry has no player; unsupported eligibility fails. */
  if (!player || (player->actor.core.header_flags & 2) ||
      messiah_world_player(a->world)->player ||
      messiah_world_player_select(a->world, a->player, 1)) goto fail;
  a->actor_scale = player->actor.core.scale;
  printf("play world: count=%zu player=%llu selected=%llu scene=%u locals=%zu position=%g,%g,%g; constructor stages only\n",
         messiah_world_actor_count(a->world), (unsigned long long)a->player,
         (unsigned long long)messiah_world_player(a->world)->selected,
         player->scene, player->actor.variables.count,
         player->position.positions[0][0], player->position.positions[0][1],
         player->position.positions[0][2]);
  printf("play Bob: actor_scale=%g resource_scale=%g\n", a->actor_scale,
         spec.resource_scale);
  /* Explicit reproducible prototype RNG, not a recovered new-game seed. */
  MessiahAnimationRandom random = {{1, 2, 3}};
  size_t action_count = 0;
  int action_status = messiah_cmp_actions(a->blobs[4], a->sizes[4], NULL, 0, &action_count);
  if (action_status != -2 || !action_count || action_count > 65536) goto fail;
  MessiahCmpAction *actions = calloc(action_count, sizeof *actions);
  if (!actions) goto fail;
  action_status = messiah_cmp_actions(a->blobs[4], a->sizes[4], actions, action_count, &action_count);
  const MessiahCmpAction *initial = NULL;
  if (!action_status)
    for (size_t i = 0; i < action_count; ++i)
      if (actions[i].id == player->actor.current_action) { initial = actions + i; break; }
  if (!initial) action_status = -1;
  else action_status = messiah_world_actor_prepare_animation(a->world, a->player,
      a->blobs[4], a->sizes[4], initial, &archive, &random,
      player->actor.header_class, 16 * 1024 * 1024);
  a->actions = actions; a->action_count = action_count;
  a->archive = archive; a->random = random;
  if (action_status || !player->playback.group) {
    fprintf(stderr, "play: original initial action preparation failed %d\n", action_status);
    goto fail;
  }
  printf("play initial action: id=%u group=%zu groups=%zu rows=%u speed=%u rng_seed=1,2,3; preparation only\n",
         player->actor.current_action, player->selected_group, player->animations.group_count,
         player->playback.group->sequence.field0, player->playback.group->speed);
  const MessiahModelView *v = messiah_model_get(a->model);
  a->landing = play_landing_create(a->blobs[4], a->sizes[4]);
  if (!a->landing) goto fail;
  a->neutral = player->playback.group;
  player->pose_binding.first = player->playback.group;
  player->poses = calloc(v->node_count * 12, sizeof(float));
  player->pose_count = v->node_count;
  a->textures = calloc(v->texture_count, sizeof(PlayModelTexture));
  if (!player->poses || !a->textures)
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
static int play_action(PlayModel *a, unsigned clip) {
  MessiahWorldActor *p = messiah_world_actor_get(a->world, a->player);
  uint16_t id = action_ids[clip];
  if (p->actor.current_action == id) return 0;
  const MessiahCmpAction *action = NULL;
  for (size_t i = 0; i < a->action_count; ++i)
    if (a->actions[i].id == id) { action = a->actions + i; break; }
  int rc = action ? messiah_world_actor_spawn_action(a->world, a->player,
      a->blobs[4], a->sizes[4], id, action, &a->archive, &a->random,
      p->actor.header_class, 16 * 1024 * 1024) : -1;
  if (rc || p->actor.current_action != id) {
    fprintf(stderr, "play action rejected: requested=%u current=%u status=%d\n", id, p->actor.current_action, rc);
    return -1;
  }
  printf("play action: id=%u previous=%u rows=%u speed=%u blend=%u\n", id,
         p->previous_action, p->playback.group->sequence.field0,
         p->playback.group->speed, p->playback.blend_total);
  ++a->transitions;
  return 0;
}
int play_model_sync(PlayModel *a, const float center[3], float yaw, unsigned reset_serial) {
  if (!a || !center || !isfinite(yaw) || !play_model_player(a)) return -1;
  for (unsigned i = 0; i < 3; ++i) if (!isfinite(center[i])) return -1;
  MessiahWorldActor *p = messiah_world_actor_get(a->world, a->player);
  float angle = fmodf(yaw, 360) * 0.017453292519943295f;
  float c = cosf(angle), s = sinf(angle);
  float matrix[12] = {c,0,-s,0,1,0,s,0,c,0,0,0};
  if (!a->placement_ready || reset_serial != a->reset_serial) {
    if (play_action(a, PLAY_IDLE)) return -1;
    for (unsigned i = 0; i < 5; ++i) memcpy(p->position.positions[i], center, 12);
    /* Explicit prototype teleport reset, not original save restoration. */
    a->clip = PLAY_IDLE; a->landing_done = 0;
    a->flight = a->held_ticks = a->released_ticks = 0;
    a->scripted_air = 0;
    a->brief_ground_loss = 0;
    a->flap_strength = a->downward_pull = a->jump_counter = 0;
    p->actor.core.header_flags &= (uint16_t)~8u;
    p->animation_events = p->actor.core.header_flags;
    p->playback.phase = 0;
    p->playback.previous_group = NULL;
    p->playback.blend_left = p->playback.blend_total = 0;
    p->pose_binding = (MessiahAnimationPoseBinding){.first=p->playback.group};
  } else if (memcmp(p->position.positions[0], center, 12)) {
    memcpy(p->position.positions[3], p->position.positions[0], 12);
    memcpy(p->position.positions[0], center, 12);
  }
  memcpy(p->requested_position, center, 12);
  memcpy(p->orientation, matrix, sizeof matrix);
  p->position.valid = 1;
  a->placement_ready = 1; a->reset_serial = reset_serial;
  return 0;
}
static int landing_action(void *context, uint32_t id) {
  if (id != 588) return -1;
  return play_action(context, PLAY_LAND);
}
static int falling_action(void *context, uint32_t id) {
  return id == 580 ? play_action(context, PLAY_FALL) : -1;
}
int play_model_air_step(PlayModel *a, int grounded, float velocity,
                       int pressed, int held, int moving, float *vertical_step) {
  if (!a || !vertical_step || !isfinite(velocity) || !play_model_player(a)) return -1;
  MessiahWorldActor *p = messiah_world_actor_get(a->world, a->player);
  if (grounded) {
    a->flight = 0;
    if (!pressed) return 0;
    /* Prototype ground eligibility; CharMain default BobJumpSpeed=15.
     * Original Sub_CheckJumpFallDown/root-motion entry is still pending. */
    a->flight = PLAY_AIR; a->scripted_air = 1;
    a->downward_pull = 15; a->jump_counter = 0;
    p->actor.core.header_flags &= (uint16_t)~8u;
    if (messiah_actor_state(&p->actor,NULL,39,1|2|4|8,32)) return -1;
  } else if (!a->flight && pressed) {
    a->flight = PLAY_FLAP; a->flap_strength = 0;
    a->scripted_air = 1;
    a->downward_pull = velocity / 60;
    a->held_ticks = a->released_ticks = 0;
  }
  if (!a->flight) return 0;
  if (play_action(a, a->flight)) return -1;
  float movement[3] = {0};
  if (a->flight == PLAY_AIR) {
    /* Publish observed held/movement input for Sub_Jump. The prototype does
     * not yet publish original wall-angle globals or horizontal air physics. */
    p->actor.core.flags=(p->actor.core.flags & ~UINT32_C(0x801)) |
                         (held?0x800u:0u) | (moving?0u:1u);
    if (!grounded && velocity==0 && a->downward_pull>0) a->downward_pull=0;
    if (play_jump_run(a->landing,&p->actor,p->playback.phase,&a->jump_counter,
                       &a->downward_pull,movement,falling_action,a)) return -1;
    if (p->actor.state & 4) {
      a->flight=PLAY_FLAP; a->flap_strength=-1;
      a->held_ticks=a->released_ticks=0;
    } else if (p->actor.state & 2) a->flight=0;
    *vertical_step=movement[1];
    return 1;
  }
  if (a->flight == PLAY_FLAP) {
    if (play_flap_run(a->landing, &p->playback.phase, &a->flap_strength, movement)) return -1;
    /* BobGen flying branch and CharMain defaults. Full actor/input scheduling
     * remains pending; horizontal movement and jump eligibility stay prototype. */
    if (held) {
      a->released_ticks = 0;
      if (++a->held_ticks > 15) a->flight = PLAY_GLIDE;
    } else {
      a->held_ticks = 0;
      if (++a->released_ticks < 10) a->flap_strength += .3f;
      else a->flight = 0;
    }
    a->downward_pull -= a->flap_strength > 1 ? .1f : .2f;
  } else {
    if (!held) a->flight = 0;
    a->downward_pull -= .2f;
  }
  /* Move is displacement per simulation tick, not acceleration. Bob's
   * upright orientation leaves local Y unchanged. Collision owns placement. */
  *vertical_step = movement[1] + a->downward_pull;
  return 1;
}
int play_model_tick(PlayModel *a, float travel, int grounded, float velocity) {
  if (!a || !play_model_player(a) || !isfinite(travel) || travel < 0 || !isfinite(velocity)) return -1;
  unsigned clip = !grounded ? (velocity > 0 ? PLAY_AIR : PLAY_FALL) :
                             (travel > .05f ? PLAY_WALK : PLAY_IDLE);
  /* Prototype ground probes can briefly miss an edge/seam. Keep locomotion
   * for at most three slow falling ticks; collision still advances normally.
   * Actual scripted jumps/flights and sustained falls get no such grace. */
  if (grounded) a->brief_ground_loss=0;
  else if (a->brief_ground_loss<4) ++a->brief_ground_loss;
  if (!grounded && !a->scripted_air && a->brief_ground_loss<=3 &&
      velocity<=0 && velocity>=-30 && (a->clip==PLAY_IDLE || a->clip==PLAY_WALK))
    clip=travel>.05f?PLAY_WALK:PLAY_IDLE;
  MessiahWorldActor *p = messiah_world_actor_get(a->world, a->player);
  if (!grounded && a->scripted_air)
    clip = a->flight ? (p->actor.current_action == 572 ? PLAY_AIR :
                       p->actor.current_action == 578 ? PLAY_GLIDE : PLAY_FLAP) : PLAY_FALL;
  if (a->clip == PLAY_AIR || a->clip == PLAY_FALL || a->clip == PLAY_FLAP || a->clip == PLAY_GLIDE) {
    if (play_landing_run(a->landing, &p->actor, grounded, landing_action, a)) return -1;
    if (grounded) {
      if (p->actor.current_action == 588) { clip = PLAY_LAND; a->landing_done = 0; }
      else clip = a->clip; /* Respect the original ceiling-contact rejection. */
    }
  } else if (a->clip == PLAY_LAND && grounded && !a->landing_done) clip = PLAY_LAND;
  if (grounded) { a->flight = 0; a->scripted_air = 0; }
  if (play_action(a, clip)) return -1;
  /* Original461879..461891 clears the consumed end event after script work,
   * before the next clock. Preserve other actor+180 flags. */
  MessiahAnimationClock clock = {p->playback.phase, p->actor.actor_flags,
                                 p->actor.core.flags, (uint16_t)(p->actor.core.header_flags & ~8u)};
  MessiahAnimationClockEffect effect;
  if (messiah_animation_clock_step(&clock, p->playback.group, p->playback.action, &effect) ||
      effect.release_constraint || effect.rotation_degrees) return -1;
  MessiahAnimationPlayback playback = p->playback;
  MessiahAnimationPoseBinding binding = p->pose_binding;
  playback.phase = clock.phase;
  if (messiah_animation_pose_bind(&playback, &binding)) return -1;
  p->playback = playback; p->pose_binding = binding;
  p->actor.actor_flags = clock.state; p->actor.core.flags = clock.core_flags;
  p->actor.core.header_flags = clock.events;
  p->animation_events = clock.events;
  a->landing_done = clip == PLAY_LAND && effect.ended;
  a->clip = clip; ++a->state_ticks[clip];
  return 0;
}
static int play_pose(PlayModel *a, int neutral) {
  const MessiahModelView *v = messiah_model_get(a->model);
  MessiahWorldActor *player = messiah_world_actor_get(a->world, a->player);
  MessiahAnimationPoseBinding binding = player->pose_binding;
  if (neutral) binding = (MessiahAnimationPoseBinding){.first=a->neutral};
  if (!binding.first) return -1;
  float height, scale, previous_scale = 1;
  memcpy(&height, v->geometry + 8, 4);
  if (messiah_pose_animation_scale(height, &binding.first->sequence, &scale) ||
      (binding.second && messiah_pose_animation_scale(height, &binding.second->sequence, &previous_scale))) return -1;
  MessiahPoseState state = {0};
  state.flags = 1;
  state.world[0] = state.world[4] = state.world[8] = 1;
  state.packed_frame = binding.packed_frame;
  state.second_frame = binding.second_frame;
  state.blend = binding.second ? binding.blend : 0;
  int rc = messiah_pose_evaluate(
      v->geometry + v->node_offset, v->geometry_size - v->node_offset,
      v->node_count, &binding.first->sequence, 0, scale,
      binding.second ? &binding.second->sequence : NULL, 0, previous_scale,
      NULL, 1024 * 1024, &state, player->poses, v->node_count * 12, NULL, 0);
  if (!rc) player->pose = state;
  return rc;
}
const MessiahModelView *play_model_view(const PlayModel *a) {
  return a ? messiah_model_get(a->model) : NULL;
}
const PlayModelTexture *play_model_textures(const PlayModel *a) {
  return a ? a->textures : NULL;
}
int play_model_mesh(PlayModel *a, MessiahModelMesh **out) {
  if (!a || !a->placement_ready || !play_model_player(a) || !out) return -1;
  const MessiahWorldActor *player = play_model_player(a);
  const float *position = player->position.positions[0];
  const MessiahModelView *v = messiah_model_get(a->model);
  MessiahModelMesh *mesh = NULL;
  /* Stable floor anchor always comes from neutral idle, even when spawning in
   * air. */
  if (!a->bounds_known) {
    if (play_pose(a, 1) ||
        messiah_model_mesh_create(a->model, player->poses, v->node_count, 1,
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
  int rc = play_pose(a, 0);
  if (rc) {
    fprintf(stderr, "play pose status=%d clip=%u\n", rc, a->clip);
    return -1;
  }
  rc = messiah_model_mesh_create(a->model, player->poses, v->node_count, 1,
                                 16 * 1024 * 1024, &mesh);
  if (rc) {
    fprintf(stderr, "play mesh status=%d\n", rc);
    return -1;
  }
  float c = player->orientation[0], sn = player->orientation[6];
  for (size_t i = 0; i < mesh->point_count; ++i) {
    float *p = mesh->points[i].position, x = p[0] * a->actor_scale,
          y = p[1] * a->actor_scale, z = p[2] * a->actor_scale;
    p[0] = position[0] + c * x + sn * z;
    p[1] = position[1] - 30 - a->foot_height + y;
    p[2] = position[2] - sn * x + c * z;
  }
  *out = mesh;
  return 0;
}

float play_model_start_yaw(const PlayModel *a) {
  const MessiahWorldActor *player = play_model_player(a);
  return player ? fmodf(player->rotation_delta[1], 4096.0f) * (360.0f / 4096.0f) : 0;
}

const MessiahWorldActor *play_model_player(const PlayModel *a) {
  if (!a || !a->world) return NULL;
  const MessiahWorldPlayer *selection = messiah_world_player(a->world);
  if (!selection || selection->player != a->player ||
      selection->selected != a->player) return NULL;
  return messiah_world_actor_get(a->world, selection->player);
}

int play_model_movement_locked(const PlayModel *a) {
  return a && a->clip == PLAY_LAND && !a->landing_done;
}
