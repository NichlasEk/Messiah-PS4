#ifndef MESSIAH_PLAY_MODEL_H
#define MESSIAH_PLAY_MODEL_H
#include "messiah_model_mesh.h"
#include "messiah_world_actor.h"
typedef struct PlayModel PlayModel;
typedef struct {
  unsigned width, height;
  const unsigned char *rgba;
} PlayModelTexture;
/* Prototype animation scheduling, shared by graphics backends. */
/* spawn is the selected scene header point, before prototype collision offsets.
 * Creates a private one-scene registry (native scene token1, serial0). */
PlayModel *play_model_create(const char *app, const float spawn[3]);
/* Live prototype placement and local-space pose; not original frame scheduling. */
const MessiahWorldActor *play_model_player(const PlayModel *model);
/* Script Euler Y converted to prototype degrees; no original rotation scheduler. */
float play_model_start_yaw(const PlayModel *model);
int play_model_movement_locked(const PlayModel *model);
void play_model_destroy(PlayModel *model);
/* Publish collision-center placement. reset_serial changes reset all snapshots.
 * Same placement is idempotent; finite validation precedes every write. */
int play_model_sync(PlayModel *model, const float center[3], float yaw, unsigned reset_serial);
/* Recovered transition/clock/binding, explicit prototype 60Hz eligibility. */
int play_model_tick(PlayModel *model, float travel, int grounded, float velocity);
/* Prototype ground eligibility enters compiled Sub_Jump; held completion enters
 * flapping. A fresh press while falling also starts flapping. moving is the
 * observed horizontal input, used for original stationary jump lift.
 * Runs compiled jump/flap control before collision; returns 1 with world Y
 * displacement, 0 for ordinary prototype gravity, negative on error. */
int play_model_air_step(PlayModel *model, int grounded, float velocity,
                       int pressed, int held, int moving, float *vertical_step);
const MessiahModelView *play_model_view(const PlayModel *model);
const PlayModelTexture *play_model_textures(const PlayModel *model);
/* Allocates posed mesh in world coordinates; caller destroys with
 * model_mesh_destroy. */
int play_model_mesh(PlayModel *model, MessiahModelMesh **mesh);
#endif
