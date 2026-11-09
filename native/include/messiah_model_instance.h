#ifndef MESSIAH_MODEL_INSTANCE_H
#define MESSIAH_MODEL_INSTANCE_H
#include "messiah_dcr_model.h"
#include "messiah_actor.h"
typedef struct MessiahModelInstance MessiahModelInstance;
typedef struct {
    uint32_t flags;
    uint16_t channel_mask;
    float opacity,factors[4];
    uint8_t auxiliary[16];
    uint32_t buffer_flags[2];
    size_t record_capacity,vector_capacity,index_capacity;
    uint16_t record_limit,vector_limit,index_limit;
    void *records,*vectors,*indices,*pairs;
    const MessiahModel *model; /* Borrowed: must outlive this instance. */
    float effect_value; /* Original instance88, Call23 parameter. */
    MessiahModelRotations rotations; /* Owned array, original instance+18 list; initially empty. */
} MessiahModelInstanceView;
/* Per-instance portion of442510, borrowing the resource. Actor flag0x20 with
 * zero model nodes skips work buffers. Header capacity is the quality-selected
 * u16 at actorheader+0x3c;0 uses original defaults. memory_limit bounds total
 * private allocation. -1 invalid, -2 memory limit, -3 allocation; *out unchanged
 * on failure. Shared renderer workspace/global fallback mesh are not created.
 * No pose, actor registration or draw submission is implied by success. */
int messiah_model_instance_create(const MessiahModel *model,uint8_t actor_flags,
    uint16_t header_capacity,size_t memory_limit,MessiahModelInstance **out);
/* Bind the private instance to an initialized actor's matching model spec.
 * Caller supplies the resource loaded for this spec; it remains borrowed.
 * Quality0..2 selects header+3c/3e/40 (original4425d7). Uses actor_flags low
 * byte (runtime+18c). No script/world registration or shared-resource registry.
 * Same errors and failure-atomic output as create; mismatched definitions fail. */
int messiah_model_instance_create_for_actor(const MessiahModel *model,
    const MessiahActorModelSpec *spec,const MessiahActorInstance *actor,
    unsigned quality,size_t memory_limit,MessiahModelInstance **out);
MessiahModelInstanceView *messiah_model_instance_get(MessiahModelInstance *instance);
int messiah_model_instance_effect23(MessiahModelInstance *instance,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope);
void messiah_model_instance_destroy(MessiahModelInstance *instance);
#endif
