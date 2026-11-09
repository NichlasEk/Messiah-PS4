#ifndef MESSIAH_ACTOR_H
#define MESSIAH_ACTOR_H
#include "messiah_cmp.h"
/* Core header-derived actor fields, before AI/model/script allocation.
 * Unknown meanings retain their original runtime offset in the name. */
typedef struct {
    uint32_t flags;
    uint16_t header_flags, body_radius, feet_radius;
    int16_t field1bc, health, health_limit;
    uint8_t class_bits, type, field213, field1c0;
    float scale, body_offset, feet_offset, gravity, terminal_velocity;
} MessiahActorCore;
/* Reproduces 442a00..442af5 header copies. Preserves existing flags except
 * original OR 0x100; invalid/truncated/nonfinite input preserves whole output.
 * No AI, model, animation, variables, position or world association created. */
int messiah_actor_core_from_header(const uint8_t *header,size_t size,MessiahActorCore *core);
/* Resolve actual actor/header IDs first; both outputs atomic on failure. */
int messiah_actor_core_from_cmp(const uint8_t *data,size_t size,int32_t id,
    MessiahCmpActor *definition,MessiahActorCore *core);
#endif
