#ifndef MESSIAH_WORLD_ACTOR_H
#define MESSIAH_WORLD_ACTOR_H
#include "messiah_model_instance.h"
#include "messiah_ai.h"
#include "messiah_action_animation.h"
/* Native ownership container, not original list order or scheduler semantics. */
typedef struct MessiahWorldActors MessiahWorldActors;
typedef struct {
    MessiahActorInstance actor;
    MessiahActorPosition position;
    MessiahAIState ai;
    MessiahModelInstance *model_instance;
    uint32_t scene,serial;
    float orientation[12],action_rotation[12];
    MessiahActionAnimations animations; /* Owned arrays; archive bytes borrowed. */
    uint8_t action_record[52],animation_ordinal,animation_ready;
    size_t selected_group;
    float animation_scale;
} MessiahWorldActor;
/* Fixed capacity; registry_limit bounds its allocation. Each spawn separately
 * bounds locals + private model allocation with actor_limit. No total-world
 * asset budget implied. 0 success,-1 invalid,-2 capacity/budget,-3 allocation.
 * Outputs unchanged on failure. */
int messiah_world_actors_create(size_t capacity,size_t registry_limit,MessiahWorldActors **out);
void messiah_world_actors_destroy(MessiahWorldActors *world);
/* Caller supplies an already loaded matching model and valid scene token.
 * Model remains borrowed and must outlive all actors using it. CMP is not
 * retained. This standalone spawn initializes identity orientation, with no
 * supplied matrix or parent actor; pending/parent spawns need their own path.
 * Serial is caller-assigned, not inferred from handles. Native
 * nonzero handles never repeat within a registry, including after removal.
 * This initializes known constructor stages only: no action validation,
 * animation, collision association, pending-script override or activation. */
int messiah_world_actor_spawn(MessiahWorldActors *world,const uint8_t *cmp,
    size_t size,int32_t actor_id,const MessiahModel *model,unsigned quality,
    uint32_t scene,uint32_t serial,const float spawn[3],size_t actor_limit,uint64_t *handle);
/* Borrowed state valid until this actor is removed or registry destroyed.
 * Owning members (variables.data/model_instance/animations) must not be
 * replaced/freed. Keep animation resource metadata and archive bytes immutable. */
MessiahWorldActor *messiah_world_actor_get(MessiahWorldActors *world,uint64_t handle);
int messiah_world_actor_remove(MessiahWorldActors *world,uint64_t handle);
/* Prepare current-action resources once, using a validated CMP action entry.
 * Copies the action record; archive bytes must outlive the actor. Consumes the
 * caller's RNG only on success. combined_class includes linked actors supplied
 * by caller. Budget bounds arrays. No action transition, frame advance or pose
 * evaluation. Missing match/model skeleton mismatch rejects atomically.
 * Same error codes as spawn; actor and RNG unchanged on failure. */
int messiah_world_actor_prepare_animation(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *cmp,size_t size,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t memory_limit);
size_t messiah_world_actor_count(const MessiahWorldActors *world);
#endif
