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
/* Finite two-component helpers from the original contact-angle producer.
 * Normalize leaves zero vectors unchanged. Angle expects normalized vectors,
 * clamps their dot product, and returns signed supplemental angle units
 * (approximately 4096 per turn), rounded to double before integer truncation.
 * Invalid input returns -1 without changing outputs. */
int messiah_collision_normalize(float vector[2],double *length);
int messiah_collision_angle(const float a[2],const float b[2],double *angle);
/* Explicit X/Z contact normal, facing and displacement supplied by caller.
 * Does not find contacts or set material flags. Updates both angle valid bits
 * atomically; invalid input leaves state unchanged. */
int messiah_collision_angles(MessiahCollisionState *state,const float normal[2],
                             const float facing[2],const float displacement[2]);
#endif
