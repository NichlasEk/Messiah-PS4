/* Vulkan scene diagnostic: distinct from the playable PC prototype. */
#include "gpu.h"
#include "messiah_3dx.h"
#include "play_frame_stats.h"
#include "play_camera.h"
#include "play_model.h"
#include "play_render.h"
#include "play_motion.h"
#include "play_pad.h"
#ifdef __PS4__
#include "play_audio.h"
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __PS4__
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#endif
static void *read_file(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return NULL;
  }
  long n = ftell(f);
  if (n < 128 || n > 128 * 1024 * 1024) {
    fclose(f);
    return NULL;
  }
  rewind(f);
  void *p = malloc((size_t)n);
  if (!p || fread(p, 1, (size_t)n, f) != (size_t)n) {
    free(p);
    p = NULL;
  }
  fclose(f);
  *size = (size_t)n;
  return p;
}
static void project(const SceneVertex *source, SceneVertex *out, size_t count,
                    const float target[3], float yaw, float pitch,
                    float distance) {
  double right[3],back[3],up[3];
  play_camera_axes(yaw*180/3.141592653589793,pitch*180/3.141592653589793,right,up,back);
  const float near = 1, far = 30000, f = 1 / tanf(.436332313f);
  for (size_t i = 0; i < count; ++i) {
    float x = 0, y = 0, z = -distance;
    for (unsigned j = 0; j < 3; ++j) {
      float d = source[i].position[j] - target[j];
      x += d * right[j];
      y += d * up[j];
      z += d * back[j];
    }
    out[i] = source[i];
    out[i].position[0] = x * f / (1280.0f / 720);
    out[i].position[1] = -y * f;
    out[i].position[2] = far / (near - far) * z + far * near / (near - far);
    out[i].position[3] = -z;
  }
}
/* Convert the shared posed model into material batches. */
static int actor_vertices(PlayModel *model, SceneVertex *vertices,
                          size_t capacity, size_t first, SceneBatch *batches,
                          unsigned texture_base, PlayRender *render, double alpha) {
  const MessiahModelMesh *mesh = NULL;
  if (play_render_sample(render, alpha, &mesh))
    return -1;
  const MessiahModelView *view = play_model_view(model);
  const PlayModelTexture *textures = play_model_textures(model);
  size_t at = first;
  int result = -1;
  for (size_t part = 0; part < view->part_count; ++part) {
    unsigned t = view->parts[part].texture;
    if (t >= view->texture_count)
      goto done;
    batches[part] = (SceneBatch){(unsigned)at, 0, texture_base + t};
    for (size_t i = 0; i < mesh->triangle_count; ++i) {
      if (mesh->triangles[i].part != part)
        continue;
      for (unsigned j = 0; j < 3; ++j) {
        if (at >= capacity)
          goto done;
        const MessiahSkinPoint *point =
            mesh->points + mesh->triangles[i].index[j];
        SceneVertex *v = vertices + at++;
        memcpy(v->position, point->position, 3 * sizeof(float));
        v->position[3] = 1;
        v->uv[0] = point->uv[0] / textures[t].width;
        v->uv[1] = point->uv[1] / textures[t].height;
      }
    }
    batches[part].count = (unsigned)at - batches[part].first;
  }
  if (at == capacity)
    result = 0;
done:
  return result;
}
int scene_gpu_depth_check(const char *capture,int moved);
int main(int argc, char **argv) {
#ifdef __PS4__
  FILE *probe = fopen("/app0/clear-check", "rb");
  if (probe) {
    fclose(probe);
    return scene_gpu_depth_check(NULL,1);
  }
  probe = fopen("/app0/depth-check", "rb");
  if (probe) {
    fclose(probe);
    return scene_gpu_depth_check(NULL,0);
  }
#endif
  if (getenv("MESSIAH_GPU_DEPTH_CHECK"))
    return scene_gpu_depth_check(argc == 3 ? argv[2] : NULL,argc==3 && !strcmp(argv[1],"--clear"));
#ifdef __PS4__
  const char *path = "/data/messiah/pc/3dxprj/S1R4.3dx";
  FILE *log = fopen("/data/messiah-gpu.log", "a");
  if (log) {
    setvbuf(log, NULL, _IONBF, 0);
    fprintf(log, "Starting geometry diagnostic\n");
  }
#else
  if (argc != 3 && argc != 4) {
    fprintf(stderr, "usage: %s scene.3dx capture.ppm [app-directory]\n",
            argv[0]);
    return 2;
  }
  const char *path = argv[1];
#endif
  size_t size = 0;
  unsigned char *data = read_file(path, &size);
#ifdef __PS4__
  if (!data) {
    path = "/app0/S1R4.3dx";
    data = read_file(path, &size);
  }
#endif
  if (!data) {
    fprintf(stderr, "Missing scene: %s\n", path);
    return 1;
  }
  unsigned nm = data[2] | data[3] << 8, nt = data[16] | data[17] << 8;
  MessiahMesh *meshes = calloc(nm ? nm : 1, sizeof *meshes);
  MessiahTexture *textures = calloc(nt ? nt : 1, sizeof *textures);
  Messiah3dx scene;
  if (!meshes || !textures ||
      messiah_3dx_open(&scene, data, size, meshes, nm, textures, nt))
    return 1;
  size_t count = 0;
  for (unsigned i = 0; i < nm; ++i)
    if (messiah_3dx_mesh_drawable(&scene, i) == 1)
      count += (size_t)meshes[i].triangles * 3 + (size_t)meshes[i].quads * 6;
  if (!count || count > 10000000)
    return 1;
  float target[3];
  if (messiah_3dx_spawn_point(data, size, target))
    return 1;
  PlayModel *actor = NULL;
#ifdef __PS4__
  const char *app =
      !strcmp(path, "/app0/S1R4.3dx") ? "/app0/app" : "/data/messiah";
  actor = play_model_create(app, target);
  if (!actor)
    return 1;
#else
  if (argc == 4 && !(actor = play_model_create(argv[3], target)))
    return 1;
#endif
  CollisionProbe collision = {0};
  PlayMotion motion = {0};
#ifdef __PS4__
  PlayCamera follow = {0};
#endif
  PlayRender render = {0};
  if (actor) {
    motion.yaw = play_model_start_yaw(actor);
    if (probe_workspace(&collision, &scene))
      return 1;
    memcpy(collision.spawn, target, sizeof target);
    collision.spawn[1] += 60;
    memcpy(collision.position, collision.spawn, sizeof target);
  }
  size_t scene_count = count, texture_count = nt, batch_count = nt;
  if (actor) {
    MessiahModelMesh *mesh = NULL;
    if (play_model_sync(actor, collision.position, motion.yaw, motion.resets) ||
        play_model_mesh(actor, &mesh))
      return 1;
    count += mesh->triangle_count * 3;
    messiah_model_mesh_destroy(mesh);
    texture_count += play_model_view(actor)->texture_count;
    batch_count += play_model_view(actor)->part_count;
    memcpy(target, collision.position, sizeof target);
  }
  SceneVertex *source = calloc(count, sizeof *source),
              *output = calloc(count, sizeof *output);
  SceneTexture *tex = calloc(texture_count, sizeof *tex);
  SceneBatch *batches = calloc(batch_count, sizeof *batches);
  if (!source || !output || !tex || !batches)
    return 1;
  if (actor) {
    const PlayModelTexture *t = play_model_textures(actor);
    for (size_t i = 0; i < play_model_view(actor)->texture_count; ++i)
      tex[nt + i] = (SceneTexture){t[i].width, t[i].height, t[i].rgba, 1};
  }
  size_t at = 0;
  unsigned order[] = {0, 1, 3, 1, 2, 3};
  for (unsigned material = 0; material < nt; ++material) {
    MessiahTexture *t = textures + material;
    size_t pixels = (size_t)t->width * t->height;
    if (t->external || t->bits != 8 || t->palette < 0 ||
        (unsigned)t->palette >= scene.palette_count || !pixels ||
        pixels > 16777216)
      return 1;
    unsigned char *rgba = malloc(pixels * 4);
    if (!rgba)
      return 1;
    const unsigned char *palette =
        data + scene.palette_offset + (size_t)t->palette * 768;
    for (size_t k = 0; k < pixels; ++k) {
      memcpy(rgba + k * 4, palette + data[t->pixel_offset + k] * 3, 3);
      rgba[k * 4 + 3] = 255;
    }
    tex[material] = (SceneTexture){t->width, t->height, rgba, 0};
    batches[material].first = (unsigned)at;
    batches[material].texture = material;
    for (unsigned i = 0; i < nm; ++i)
      for (int q = 0; q < 2; ++q)
        for (unsigned j = 0; j < (q ? meshes[i].quads : meshes[i].triangles);
             ++j) {
          uint16_t ids[4];
          float uv[8];
          int32_t mat;
          if (messiah_3dx_mesh_drawable(&scene, i) != 1)
            continue;
          if (messiah_3dx_polygon(&scene, i, q, j, ids, uv, &mat))
            return 1;
          if (mat != (int32_t)material)
            continue;
          for (unsigned k = 0; k < (q ? 6u : 3u); ++k) {
            unsigned corner = q ? order[k] : k;
            float local[3];
            double world[3];
            if (messiah_3dx_vertex(&scene, i, ids[corner], local, world))
              return 1;
            SceneVertex *v = source + at++;
            for (unsigned c = 0; c < 3; ++c)
              v->position[c] = (float)world[c];
            v->position[3] = 1;
            v->uv[0] = uv[corner * 2];
            v->uv[1] = uv[corner * 2 + 1];
          }
        }
    batches[material].count = (unsigned)at - batches[material].first;
  }
  if (at != scene_count) {
    fprintf(stderr, "Unsupported material reference\n");
    return 1;
  }
  if (actor && (play_render_capture(&render,actor,motion.resets) || actor_vertices(actor, source, count,
                               scene_count, batches + nt, nt, &render, 1)))
    return 1;
  float yaw = 3.14159265f, pitch = .261799f, distance = actor ? 220 : 400;
  SceneGpu *gpu = scene_gpu_create(count, tex, texture_count);
  if (!gpu)
    return 1;
#ifdef __PS4__
  (void)argc;
  (void)argv;
  int rc = sceUserServiceInitialize(NULL);
  if (rc && (unsigned)rc != ORBIS_USER_SERVICE_ERROR_ALREADY_INITIALIZED)
    return 1;
  int user = -1;
  if (sceUserServiceGetInitialUser(&user) || scePadInit())
    return 1;
  typedef char
      PadButtonsMatch[(PLAY_PAD_CROSS == ORBIS_PAD_BUTTON_CROSS &&
                       PLAY_PAD_TRIANGLE == ORBIS_PAD_BUTTON_TRIANGLE &&
                       PLAY_PAD_OPTIONS == ORBIS_PAD_BUTTON_OPTIONS)
                          ? 1
                          : -1];
  (void)sizeof(PadButtonsMatch);
  int pad = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
  if ((unsigned)pad == ORBIS_PAD_ERROR_ALREADY_OPENED)
    pad = scePadGetHandle(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0);
  if (pad <= 0)
    return 1;
  PlayAudio *audio = play_audio_create(app);
  if (!audio) {
    if (log)
      fprintf(log, "native_audio=INIT_FAILED\n");
    return 1;
  }
  FILE *script_marker = fopen("/app0/sound-script-check", "rb");
  if (script_marker) {
    fclose(script_marker);
    int result = play_audio_script_probe(audio);
    if (log)
      fprintf(log, "native_script_audio=%s\n", result ? "FAIL" : "PASS");
    play_audio_destroy(audio);
    scePadClose(pad);
    if (log)
      fclose(log);
    return result ? 1 : 0;
  }
  FILE *demo_marker = fopen("/app0/play-demo", "rb");
  int demo = demo_marker != NULL;
  if (demo_marker)
    fclose(demo_marker);
  demo_marker = fopen("/app0/play-flight-demo", "rb");
  if (demo_marker) { demo = 2; fclose(demo_marker); }
  demo_marker = fopen("/app0/play-jump-demo", "rb");
  if (demo_marker) { demo = 3; fclose(demo_marker); }
  PlayFrameStats stats={0};
  uint64_t last = sceKernelGetProcessTime();
  unsigned frames = 0;
  double accumulator = 0, render_alpha = 1;
  PlayPad input = {0};
  double framing_max = 0;
  unsigned framing_clipped = 0;
  int jump_pending = 0, paused = 0;
  for (;;) {
    OrbisPadData state = {0};
    uint64_t now = sceKernelGetProcessTime();
    play_frame_record(&stats,(double)(now-last)/1000000,log);
    float dt = fminf((float)(now - last) / 1000000, .1f);
    last = now;
    float forward = 0, side = 0;
    int connected = scePadReadState(pad, &state) >= 0 && state.connected;
    play_pad_sample(&input, connected, state.buttons, state.leftStick.x,
                    state.leftStick.y, state.rightStick.x, state.rightStick.y);
    if (input.pause)
      paused = !paused;
    if (input.jump)
      jump_pending = 1;
    if (!connected)
      jump_pending = 0;
    if (input.reset) {
      play_reset(&collision, &motion);
      jump_pending = 0;
    }
    if (input.recenter) {
      yaw = motion.yaw * 3.141592653589793 / 180;
      pitch = .261799f;
      distance = 220;
      follow.ready = 0;
    }
    if (!paused) {
      yaw += input.look_x * dt * 2;
      pitch = fmaxf(-1.2f, fminf(1.2f, pitch + input.look_y * dt * 1.5f));
      side = input.move_x;
      forward = -input.move_y;
    }
    if (demo) {
      paused = 0;
      yaw = 3.141592653589793f;
      pitch = .261799f;
      forward = motion.ticks >= 60 && motion.ticks < 210;
      side = 0;
      jump_pending = motion.ticks == 90;
      if (demo == 2) {
        forward = motion.ticks >= 60 && motion.ticks < 240;
        jump_pending = motion.ticks == 90 || motion.ticks == 102;
      }
      if (demo == 3) forward = motion.ticks >= 60 && motion.ticks < 240;
    }
    play_audio_pause(audio, paused);
    if (paused)
      jump_pending = 0;
    if (actor) {
      accumulator += paused ? 0 : (demo ? 1.0 / 60 : dt);
      while (accumulator >= 1.0 / 60) {
        int movement_locked = play_model_movement_locked(actor);
        float old[3];
        memcpy(old, collision.position, sizeof old);
        unsigned resets = motion.resets;
        float vertical_step;
        int held = demo ? jump_pending : !!(input.buttons & PLAY_PAD_CROSS);
        if (demo == 2 && motion.ticks >= 102 && motion.ticks < 140) held = 1;
        if (demo == 3 && motion.ticks >= 90 && motion.ticks < 140) held = 1;
        int flight = play_model_air_step(actor,motion.grounded,motion.velocity,
                                         jump_pending,held,!movement_locked && fabsf(forward)+fabsf(side)>.01f,&vertical_step);
        if (flight < 0) return 1;
        if (play_step_air(&collision, &scene, &motion,
                      yaw * 180 / 3.141592653589793,
                      movement_locked ? 0 : forward, movement_locked ? 0 : side,
                      jump_pending, flight ? &vertical_step : NULL))
          return 1;
        jump_pending = 0;
        float travel = resets == motion.resets
                           ? hypotf(collision.position[0] - old[0],
                                    collision.position[2] - old[2])
                           : 0;
        if (play_model_sync(actor, collision.position, motion.yaw, motion.resets)) return 1;
        if (play_model_tick(actor, travel, motion.grounded, motion.velocity)) return 1;
        if (play_render_capture(&render,actor,motion.resets)) return 1;
        play_audio_tick(audio, travel, motion.grounded, motion.jumps,
                        motion.resets, collision.position);
        accumulator -= 1.0 / 60;
      }
      memcpy(target, collision.position, sizeof target);
      if (play_model_sync(actor, collision.position, motion.yaw, motion.resets)) return 1;
      if (render.resets!=motion.resets && play_render_capture(&render,actor,motion.resets)) return 1;
      if (!paused) render_alpha=demo?1:fmin(1,accumulator*60);
      if (actor_vertices(actor, source, count,
                         scene_count, batches + nt, nt, &render, render_alpha))
        return 1;
    }
    double camera_target[3] = {target[0], target[1], target[2]},
           draw_distance = distance;
    if (actor) {
      PlayBounds bounds;
      for (unsigned k = 0; k < 3; ++k) {
        bounds.low[k] = bounds.high[k] = source[scene_count].position[k];
        for (size_t i = scene_count + 1; i < count; ++i) {
          bounds.low[k] = fmin(bounds.low[k], source[i].position[k]);
          bounds.high[k] = fmax(bounds.high[k], source[i].position[k]);
        }
      }
      if (play_camera_follow(&follow, &bounds, yaw * 180 / 3.141592653589793,
                          pitch * 180 / 3.141592653589793, 1280.0 / 720,
                          distance, paused ? 0 : (demo ? 1.0 / 60 : dt),
                          motion.resets, camera_target, &draw_distance) ||
          play_camera_distance(
              &collision, &scene, camera_target, yaw * 180 / 3.141592653589793,
              pitch * 180 / 3.141592653589793, draw_distance, &draw_distance))
        return 1;
      follow.distance = draw_distance;
      double extent = play_camera_extent(
          &bounds, camera_target, yaw * 180 / 3.141592653589793,
          pitch * 180 / 3.141592653589793, 1280.0 / 720, draw_distance);
      framing_max = fmax(framing_max, extent);
      framing_clipped += extent > 1;
      for (unsigned k = 0; k < 3; ++k)
        target[k] = (float)camera_target[k];
    }
    project(source, output, count, target, yaw, pitch, (float)draw_distance);
    scene_gpu_draw(gpu, output, count, batches, batch_count);
    ++frames;
    if (log && frames % 60 == 0)
      fprintf(log,
              "frames=%u vertices=%zu ticks=%u jumps=%u landings=%u "
              "position=%g,%g,%g\n",
              frames, count, motion.ticks, motion.jumps, motion.landings,
              collision.position[0], collision.position[1],
              collision.position[2]);
    if (log && frames % 60 == 0) {
      uint64_t mixed, nonzero;
      unsigned events;
      int error;
      play_audio_stats(audio, &mixed, &nonzero, &events, &error);
      fprintf(log,
              "native_audio mixed_frames=%llu nonzero_samples=%llu events=%u "
              "error=%d\n",
              (unsigned long long)mixed, (unsigned long long)nonzero, events,
              error);
      if (error)
        return 1;
    }
    if (demo && motion.ticks >= 360) {
      uint64_t mixed, nonzero;
      unsigned events;
      int audio_error;
      play_audio_stats(audio, &mixed, &nonzero, &events, &audio_error);
      int audio_pass = !audio_error && mixed && nonzero && events == (demo == 1 ? 5u : 6u);
      if (log)
        fprintf(log, "native_audio_demo=%s\n", audio_pass ? "PASS" : "FAIL");
      int pass = audio_pass && !framing_clipped && motion.jumps == 1 &&
                 motion.landings == 2 && !motion.resets && motion.grounded &&
                 fabsf(collision.position[0] - collision.spawn[0]) < .01f &&
                 fabsf(collision.position[1] - 31) < .01f &&
                 fabsf(collision.position[2] - collision.spawn[2] - (demo >= 2 ? 393 : 303)) < .01f;
      if (log)
        fprintf(log, "play_framing max_extent=%g clipped_frames=%u\n",
                framing_max, framing_clipped);
      if (log)
        fprintf(log, "native_play_demo=%s ticks=%u resets=%u grounded=%d\n",
                pass ? "PASS" : "FAIL", motion.ticks, motion.resets,
                motion.grounded);
      if (!pass)
        return 1;
      break;
    }
  }
  play_audio_destroy(audio);
  scePadClose(pad);
  if (log)
    fclose(log);
#else
  project(source, output, count, target, yaw, pitch, distance);
  scene_gpu_draw(gpu, output, count, batches, batch_count);
  scene_gpu_capture(gpu, argv[2]);
  printf("Vulkan geometry capture: meshes=%u vertices=%zu\n", nm, count);
#endif
  scene_gpu_destroy(gpu);
  for (unsigned i = 0; i < nt; ++i)
    free((void *)tex[i].rgba);
  free(tex);
  free(batches);
  free(source);
  free(output);
  free(meshes);
  free(textures);
  free(data);
  play_render_destroy(&render);
  play_model_destroy(actor);
  probe_free(&collision);
  return 0;
}
