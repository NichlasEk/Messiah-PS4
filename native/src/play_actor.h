#ifndef MESSIAH_PLAY_ACTOR_H
#define MESSIAH_PLAY_ACTOR_H
/* Host prototype Bob renderer. Prototype idle/walk/air animation states, not
 * the original actor scheduler. */
#include "play_camera.h"
typedef struct PlayActor PlayActor;
PlayActor *play_actor_create(const char *app, const float spawn[3]);
float play_actor_start_yaw(const PlayActor *actor);
/* Call once per 60 Hz simulation tick, using resolved horizontal travel. */
int play_actor_tick(PlayActor *actor, float travel, int grounded, float velocity);
int play_actor_air_step(PlayActor *actor, int grounded, float velocity,
                       int pressed, int held, int moving, float *vertical_step);
int play_actor_sync(PlayActor *actor, const float center[3], float yaw, unsigned resets);
int play_actor_prepare(PlayActor *actor, double alpha, PlayBounds *bounds);
/* Draw the mesh retained by the most recent prepare call. */
int play_actor_draw(PlayActor *actor);
int play_actor_movement_locked(const PlayActor *actor);
void play_actor_destroy(PlayActor *actor);
#endif
