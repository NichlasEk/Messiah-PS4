#ifndef MESSIAH_TRIGGER_H
#define MESSIAH_TRIGGER_H
#include <stdint.h>
/* Original43f956..43f9c4 spherical gate (non-plane triggers).
 * Actor position18 + body offset1a0, unsigned radius19c;
 * trigger position0c and radius24. Strict squared-distance comparison with
 * x87 ordering and double spills. Negative trigger radius is not clamped.
 * check_distance=0 bypasses the comparison, as in the original helper.
 * Finite coordinates required; radius may be nonfinite as in original data.
 * NaN squared radius fails the comparison; bypass still accepts it.
 * Invalid input preserves output. No trigger effects. */
int messiah_trigger_sphere_test(const float actor_position[3],const float body_offset[3],
    uint16_t body_radius,const float trigger_position[3],float trigger_radius,
    uint8_t check_distance,uint8_t *inside);
/* Original43f74c..43f891 plane gate: current point on/behind plane0,
 * previous point strictly in front, current point strictly behind planes1..4.
 * planes are five equations (x,y,z,d), originally mesh3c..88.
 * Finite inputs required. Geometry only; output preserved on invalid input. */
int messiah_trigger_plane_test(const float position[3],const float previous[3],
    const float planes[5][4],uint8_t *crossed);
#endif
