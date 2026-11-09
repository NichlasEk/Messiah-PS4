#ifndef MESSIAH_TRIGGER_H
#define MESSIAH_TRIGGER_H
#include <stdint.h>
/* Original43f956..43f9c4 spherical gate (non-plane triggers).
 * Actor position18 + body offset1a0, unsigned radius19c;
 * trigger position0c and radius24. Strict squared-distance comparison with
 * x87 ordering and double spills. Negative trigger radius is not clamped.
 * check_distance=0 bypasses the comparison, as in the original helper.
 * Finite inputs required; invalid input preserves output. No trigger effects. */
int messiah_trigger_sphere_test(const float actor_position[3],const float body_offset[3],
    uint16_t body_radius,const float trigger_position[3],float trigger_radius,
    uint8_t check_distance,uint8_t *inside);
#endif
