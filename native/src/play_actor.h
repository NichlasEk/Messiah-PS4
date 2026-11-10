#ifndef MESSIAH_PLAY_ACTOR_H
#define MESSIAH_PLAY_ACTOR_H
/* Host prototype Bob renderer. Prototype idle/walk/air animation states, not
 * the original actor scheduler. */
#include "play_camera.h"
typedef struct PlayActor PlayActor;
PlayActor *play_actor_create(const char *app);
/* Call once per 60 Hz simulation tick, using resolved horizontal travel. */
void play_actor_tick(PlayActor *actor, float travel, int grounded);
int play_actor_prepare(PlayActor *actor, const float position[3], float yaw,
                       PlayBounds *bounds);
/* Draw the mesh retained by the most recent prepare call. */
int play_actor_draw(PlayActor *actor);
void play_actor_destroy(PlayActor *actor);
#endif
