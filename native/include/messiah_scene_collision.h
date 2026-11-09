#ifndef MESSIAH_SCENE_COLLISION_H
#define MESSIAH_SCENE_COLLISION_H
#include "messiah_3dx.h"
#include "messiah_collision.h"
/* Test one decoded face in its serialized initial pose. No scene traversal,
 * material filtering, moving-object pose, edge/vertex tests or actor response.
 * Object token is caller-owned, never a serialized pointer. Triangle runtime
 * metadata defines indices/sentinel/local normal; unspecified bytes are zero.
 * Quads retain the original 68-byte record. Return 1 hit, 0 miss, -1 failure;
 * failure/miss preserves sweep/contact state. */
int messiah_scene_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,MessiahCollisionSweep *sweep,MessiahCollisionFace *face);
#endif
