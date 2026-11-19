#ifndef MESSIAH_PLAY_ROUTE_INPUT_H
#define MESSIAH_PLAY_ROUTE_INPUT_H
#include <stdint.h>
#include <stdio.h>
#include "play_motion.h"
/* A test input sample for the little-endian x86-64 host and Orbis targets.
 * Angles are in degrees, as consumed by play_model_move_player. */
typedef struct {
    double yaw;
    float forward,side;
    uint32_t tick,buttons;
    int32_t jump,release,held,walk;
} PlayRouteInput;
_Static_assert(sizeof(PlayRouteInput)==40,"unexpected route input layout");
/* Record post-step simulation state so the first difference can be located
 * before comparing later triggers or room transitions. */
static inline void play_route_trace(FILE *out,const PlayMotion *motion,const CollisionProbe *body) {
    fprintf(out,"route motion %u %.9g %.9g %.9g %.9g %.9g %.9g %u %u %u\n",
        motion->ticks,body->position[0],body->position[1],body->position[2],
        motion->yaw,motion->velocity,body->stride,motion->grounded,body->contacts,body->room_token);
}
#endif
