#ifndef MESSIAH_COLLISION_H
#define MESSIAH_COLLISION_H
#include <stdint.h>
enum { MESSIAH_COLLISION_ANGLE=1, MESSIAH_COLLISION_FACE=2, MESSIAH_COLLISION_MATERIAL=4 };
typedef struct {
    int16_t angle, face_angle;
    uint32_t material_flags, valid;
} MessiahCollisionState;
/* Reads explicit state, not a collision solver. Missing/unsupported data fails;
 * output is unchanged. Query IDs 18, 44, 26 follow original script defines.
 */
int messiah_collision_query(const MessiahCollisionState *state,int16_t query,
                             int32_t mask,int32_t *value);
#endif
