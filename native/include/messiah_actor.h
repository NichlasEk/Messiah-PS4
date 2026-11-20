#ifndef MESSIAH_ACTOR_H
#define MESSIAH_ACTOR_H
#include "messiah_cmp.h"
#include "messiah_model.h"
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
typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t count, size; /* Outputs on success/-2; no output changes on -1. */
} MessiahActorVariables;
/* Own copies of the actor program's local descriptors and vector payloads.
 * The first count*8 bytes work directly as a scalar-scope local table. Type2/5
 * +4 values are u32 byte offsets within this buffer, never host pointers.
 * Caller owns storage and must keep it disjoint from the immutable CMP input.
 * 0 success, -2 capacity query (buffer untouched), -1 invalid (all untouched).
 * Program ordinal must belong to an actor, not a global/subroutine program. */
int messiah_actor_variables_from_cmp(const uint8_t *data,size_t size,size_t ordinal,
    MessiahActorVariables *variables);
/* Same owned layout for the global program (owner_kind0), including all vector
 * payloads. Rejects actor/subroutine ordinals. Scalar scopes use data/count;
 * vector access uses the whole buffer. Do not copy descriptors alone. */
int messiah_global_variables_from_cmp(const uint8_t *data,size_t size,size_t ordinal,
    MessiahActorVariables *variables);
/* Borrow a mutable 12-byte vector payload; reject scalar/out-of-range entries. */
int messiah_actor_variable_vector(MessiahActorVariables *variables,size_t index,uint8_t **payload);
typedef struct {
    MessiahCmpActor definition;
    MessiahCmpSpan model_path; /* Borrowed CMP bytes, excludes terminating NUL. */
    float resource_scale; /* Header+30, distinct from actor core.scale. */
    uint16_t material_flags;
    uint16_t instance_capacity[3]; /* Header+3c,+3e,+40 by quality index. */
    int16_t shared_material_header; /* Header+34; negative means independent, otherwise dependency ID. */
} MessiahActorModelSpec;
typedef struct {
    MessiahCmpSpan header,model_path;
    float resource_scale;
    uint16_t material_flags,instance_capacity[3];
    int16_t shared_material_header;
    uint16_t header_id;
} MessiahHeaderModelSpec;
/* Resource metadata by header ID, including headers with no actor descriptor.
 * Borrowed paths, no filesystem access. Full CMP validation; output atomic. */
int messiah_header_model_spec(const uint8_t *data,size_t size,uint16_t id,
    MessiahHeaderModelSpec *out);
/* Child-to-source material dependency plan for an actor. Validates all paths
 * and rejects missing headers/cycles. 0 success, -2 capacity query (count set,
 * array untouched), -1 invalid (both outputs untouched). No allocation.
 * CMP input, output array and count must be disjoint. */
int messiah_actor_model_chain(const uint8_t *data,size_t size,int32_t actor_id,
    MessiahHeaderModelSpec *chain,size_t capacity,size_t *count);
/* Resolve actor -> header -> model path and resource options used by4421c0.
 * Whole CMP validated; missing/empty/unterminated path or nonfinite resource
 * scale rejected. No filesystem access, resource load or actor registration.
 * Output/input disjoint; output unchanged on failure. Return0/-1. */
int messiah_actor_model_spec(const uint8_t *data,size_t size,int32_t id,
    MessiahActorModelSpec *out);
typedef struct {
    MessiahCmpActor definition;
    MessiahActorCore core;
    MessiahActorVariables variables;
    MessiahModelState model;
    uint32_t state, actor_flags; /* Original+194 script State, +188 ActorFlag. */
    uint16_t initial_action;
    uint8_t field18e, rank;
    uint32_t ai_class;
    uint16_t current_action;
    uint8_t has_ai;
    uint32_t active_time;
    uint16_t field214;
    int16_t runtime_id; /* Mutable signed actor+17e, initialized from descriptor ID. */
    uint32_t header_class; /* Immutable header+104; distinct from mutable AI+160. */
} MessiahActorInstance;
/* Initialize definition/core/own locals and descriptor-derived script state.
 * Caller supplies variables.data/capacity. On -2 only required variable counts
 * change; on -1 instance/storage unchanged. Does not create a world actor or
 * load model/animation resources. Reinitialization resets locals and state. */
int messiah_actor_instance_init(const uint8_t *data,size_t size,int32_t id,
    MessiahActorInstance *instance);
/* Query 25 converts the collision fraction to an integer percentage. */
int32_t messiah_contact_distance_percent(float fraction);
/* Integer queries backed by initialized fields only. IDs1,2,3,4,7,16,22,31,45,46,
 * 50,52,66,67. Unknown/world/action-dependent queries fail without changing output. */
int messiah_actor_query(const MessiahActorInstance *actor,int16_t id,int32_t mask,int32_t *value);
/* VActionList for an actor with initialized AI class and current-action ID.
 * Uses a validated immutable CMP action index. Missing AI/list data fails;
 * a zero query returns zero without reading AI. Does not advance animation. */
int messiah_actor_action_query(const MessiahActorInstance *actor,const uint8_t *data,
    size_t size,const MessiahCmpAction *actions,size_t count,int32_t query_id,int32_t *value);
/* Type50: modes8/36 OR,38 clears bits; other modes are original no-ops. */
int messiah_actor_flag(MessiahActorInstance *actor,uint16_t mode,uint32_t mask);
/* Type9 Direction:8/36 OR and38 clear core.flags (runtime+8).
 * 42/43 OR/clear linked_flags (actor+268 target+8);44 ORs linked_flags into
 * core.flags. Caller supplies that linked field explicitly; NULL fails only
 * for42..44. Unknown modes are original no-ops. Missing target leaves state. */
int messiah_actor_direction(MessiahActorInstance *actor,uint32_t *linked_flags,
    uint16_t mode,uint32_t mask);
/* Counter stage only: increments active_time and field214 modulo32/16 bits.
 * Call once after the appropriate actor update completes, not on script failure
 * or for skipped actors. Does not run scripts, physics or animation itself. */
int messiah_actor_advance_counters(MessiahActorInstance *actor);
/* Type8 State:8 replaces,36 ORs,38 clears,39 clears then ORs replacement,
 * 44 ORs linked actor state. Every valid invocation resets field214, including
 * unknown modes. Missing actor/required linked state fails without changes. */
int messiah_actor_state(MessiahActorInstance *actor,const uint32_t *linked_state,
    uint16_t mode,uint32_t mask,uint32_t replacement);
/* Constructor position stage, original4455db..44564f. The caller supplies
 * the actual spawn point; CMP actor definitions do not contain that point.
 * Slots correspond to runtime+18,+24,+30,+3c,+48. No world registration,
 * collision association, movement or transform update is performed here. */
typedef struct { float positions[5][3]; uint32_t valid; } MessiahActorPosition;
int messiah_actor_position_init(MessiahActorPosition *, const uint8_t *header,
    size_t header_size, const float spawn[3]);
typedef struct {
    uint32_t flags;
    float velocity[3],position[3]; /* Original+13c and+18; not temporary+150. */
} MessiahActorType20Motion;
/* Full448a20 branch for actor type bit20. Clears core flags180000; action
 * byte3 bit20 skips velocity/position changes. Otherwise adjusts vertical
 * velocity by gravity*original float3.33333325 only while on the appropriate
 * side of terminal_velocity, then adds world-space velocity to position.
 * No terminal clamping: original may overshoot. No ground query for this type.
 * Rejects other types/nonfinite used inputs/results atomically. Return0/-1.
 * Does not select actor-update eligibility or perform subsequent collision. */
int messiah_actor_type20_motion(uint8_t type,uint8_t action_flags,float gravity,
    float terminal_velocity,MessiahActorType20Motion *state);
typedef struct {
    float fraction,normal_y,position[3];
    uint32_t flags;
} MessiahActorGroundContact;
typedef struct { float position[3]; uint32_t flags; } MessiahActorGroundRay;
typedef struct {
    uint32_t flags,state;
    int16_t distance;
    float velocity[3],position[3],plane[4];
} MessiahActorGroundMotion;
/* Ground response448c1e..448e36 (including fallback449043..4492c5).
 * Inputs are the primary ground query result and already-damped physical
 * velocity; caller clears core180000 before that query as original does.
 * Optional ray is the actual fallback query result, never guessed.
 * Returns-4 unchanged when that ray is required but absent, -1 invalid,
 * 0 committed. Outputs distance176, plane(actor10->7c), velocity, position,
 * core flags8 and state188. No query execution, association publication,
 * dynamic-platform correction or actor-type/eligibility selection here. */
int messiah_actor_ground_response(uint8_t action_flags,float gravity,float terminal,
    uint16_t feet_radius,float feet_offset,const MessiahActorGroundContact *contact,
    const MessiahActorGroundRay *ray,MessiahActorGroundMotion *state);
#endif
