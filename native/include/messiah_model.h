#ifndef MESSIAH_MODEL_H
#define MESSIAH_MODEL_H
#include <stdint.h>
#include "messiah_program.h"
typedef struct { float ambient[3]; } MessiahModelState;
/* Call23 original452760: writes material flags84d2 before resolving signed
 * word8 with selector1, then stores float into instance88. Invalid operand
 * leaves flag write committed, preserves old value. No draw/GPU side effect. */
int messiah_model_effect23(uint16_t *flags,float *value,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope);
/* Original ModelAmbient property update (not a renderer). No clamping. */
int messiah_model_ambient(MessiahModelState *model,int32_t red,int32_t green,int32_t blue);
typedef struct { uint16_t mode,node;float angles[3],matrix[12]; } MessiahModelRotation;
typedef struct { MessiahModelRotation *entries;size_t count,capacity; } MessiahModelRotations;
/* Type22 original45b400/45fa40: first matching node, multiply angles, rebuild
 * rotation, remove if all stored angles strictly within(-1,1). Empty list skips
 * operand resolution; missing node skips factor. Bounded and failure atomic.
 * Storage is caller-owned; removal compacts without changing remaining order. */
int messiah_model_rotations_scale(MessiahModelRotations *rotations,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope,size_t budget);
#endif
