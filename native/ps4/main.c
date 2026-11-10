/* Vulkan scene diagnostic: distinct from the playable PC prototype. */
#include "gpu.h"
#include "messiah_3dx.h"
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
static float axis(unsigned value) {
  float x = ((int)value - 128) / 127.0f;
  return fabsf(x) < .18f ? 0 : x;
}
static void project(const SceneVertex *source, SceneVertex *out, size_t count,
                    const float target[3], float yaw, float pitch,
                    float distance) {
  float right[3] = {cosf(yaw), 0, -sinf(yaw)},
        back[3] = {sinf(yaw) * cosf(pitch), sinf(pitch),
                   cosf(yaw) * cosf(pitch)};
  float up[3] = {back[1] * right[2], back[2] * right[0] - back[0] * right[2],
                 -back[1] * right[0]};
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
int scene_gpu_depth_check(const char *capture);
int main(int argc, char **argv) {
#ifdef __PS4__
  FILE *probe = fopen("/app0/depth-check", "rb");
  if (probe) {
    fclose(probe);
    return scene_gpu_depth_check(NULL);
  }
#endif
  if (getenv("MESSIAH_GPU_DEPTH_CHECK"))
    return scene_gpu_depth_check(argc == 3 ? argv[2] : NULL);
#ifdef __PS4__
  const char *path = "/data/messiah/pc/3dxprj/S1R4.3dx";
  FILE *log = fopen("/data/messiah-gpu.log", "a");
  if (log) {
    setvbuf(log, NULL, _IONBF, 0);
    fprintf(log, "Starting geometry diagnostic\n");
  }
#else
  if (argc != 3) {
    fprintf(stderr, "usage: %s scene.3dx capture.ppm\n", argv[0]);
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
    count += (size_t)meshes[i].triangles * 3 + (size_t)meshes[i].quads * 6;
  if (!count || count > 10000000)
    return 1;
  SceneVertex *source = calloc(count, sizeof *source),
              *output = calloc(count, sizeof *output);
  if (!source || !output)
    return 1;
  SceneTexture *tex = calloc(nt, sizeof *tex);
  SceneBatch *batches = calloc(nt, sizeof *batches);
  if (!tex || !batches)
    return 1;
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
    tex[material] = (SceneTexture){t->width, t->height, rgba};
    batches[material].first = (unsigned)at;
    batches[material].texture = material;
    for (unsigned i = 0; i < nm; ++i)
      for (int q = 0; q < 2; ++q)
        for (unsigned j = 0; j < (q ? meshes[i].quads : meshes[i].triangles);
             ++j) {
          uint16_t ids[4];
          float uv[8];
          int32_t mat;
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
  if (at != count) {
    fprintf(stderr, "Unsupported material reference\n");
    return 1;
  }
  float target[3];
  if (messiah_3dx_spawn_point(data, size, target))
    return 1;
  float yaw = 3.14159265f, pitch = .261799f, distance = 400;
  SceneGpu *gpu = scene_gpu_create(count, tex, nt);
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
  int pad = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
  if ((unsigned)pad == ORBIS_PAD_ERROR_ALREADY_OPENED)
    pad = scePadGetHandle(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0);
  if (pad <= 0)
    return 1;
  uint64_t last = sceKernelGetProcessTime();
  unsigned frames = 0;
  for (;;) {
    OrbisPadData state = {0};
    uint64_t now = sceKernelGetProcessTime();
    float dt = fminf((float)(now - last) / 1000000, .1f);
    last = now;
    if (scePadReadState(pad, &state) >= 0 && state.connected) {
      if (state.buttons & ORBIS_PAD_BUTTON_OPTIONS)
        break;
      yaw += axis(state.rightStick.x) * dt * 2;
      pitch = fmaxf(-1.2f,
                    fminf(1.2f, pitch + axis(state.rightStick.y) * dt * 1.5f));
      float x = axis(state.leftStick.x), z = axis(state.leftStick.y);
      target[0] += (cosf(yaw) * x + sinf(yaw) * z) * dt * 180;
      target[2] += (-sinf(yaw) * x + cosf(yaw) * z) * dt * 180;
    }
    project(source, output, count, target, yaw, pitch, distance);
    scene_gpu_draw(gpu, output, count, batches, nt);
    if (log && ++frames % 60 == 0)
      fprintf(log, "frames=%u vertices=%zu\n", frames, count);
  }
  scePadClose(pad);
  if (log)
    fclose(log);
#else
  (void)axis;
  project(source, output, count, target, yaw, pitch, distance);
  scene_gpu_draw(gpu, output, count, batches, nt);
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
  return 0;
}
