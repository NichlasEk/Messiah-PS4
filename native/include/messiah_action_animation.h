#ifndef MESSIAH_ACTION_ANIMATION_H
#define MESSIAH_ACTION_ANIMATION_H
#include "messiah_animation.h"
#include "messiah_cmp.h"
#include "messiah_actor.h"
typedef struct {
    MessiahAnimationSequence sequence;
    size_t first_part, part_count;
    uint32_t class_filter, flag_filter, speed;
    int32_t sound_id;
    uint8_t threshold, range_start, range_end, flags;
} MessiahActionAnimationGroup;
typedef struct {
    MessiahAnimation *parts;
    MessiahActionAnimationGroup *groups;
    size_t part_capacity, group_capacity;
    size_t part_count, group_count;
} MessiahActionAnimations;
/* Build archive-backed resources for a validated CMP action index entry.
 * Input, archive, and caller-owned arrays must not overlap. Retain all bytes
 * and arrays unchanged while groups are in use. No sound loading or playback.
 * 0 success, -2 capacities insufficient (counts set), -1 malformed/missing.
 * Counts only publish on 0/-2; discard array contents after other failures.
 * Empty actions succeed with zero counts. Missing archive resources fail;
 * original external-file fallback is not implemented. */
int messiah_action_animations_build(const uint8_t *, size_t, const MessiahCmpAction *,
                                    const MessiahAnimationArchive *, MessiahActionAnimations *);
/* Explicit snapshot of original globals 4f70dc/e0/e4, in that order.
 * Caller owns shared PRNG state; no implicit boot seed is assumed. */
typedef struct { uint32_t words[3]; } MessiahAnimationRandom;
uint32_t messiah_animation_random_next(MessiahAnimationRandom *);
/* First threshold/filter match, consuming one random value for nonempty groups.
 * No match is a successful query with selected=SIZE_MAX. ordinal mirrors actor
 * +16c (including byte wrap on miss); empty groups leave ordinal/RNG unchanged.
 * -1 invalid arguments, all outputs unchanged. Class must include linked actors
 * as appropriate; collecting that chain is the caller's responsibility. */
int messiah_action_animation_select(const MessiahActionAnimationGroup *, size_t,
    MessiahAnimationRandom *, uint32_t actor_class, uint32_t actor_flags,
    size_t *selected, uint8_t *ordinal);
/* Positive-type transition after resources and group selection are resolved.
 * Borrowed action records are 52 validated CMP bytes. State corresponds to
 * actor animation/model fields, independent of host pointer layout. */
typedef struct {
    const uint8_t *action;
    const MessiahActionAnimationGroup *group, *previous_group;
    uint32_t phase, model_flags;
    uint16_t blend_left, blend_total, previous_frame, current_action, body_radius;
    float body_offset;
    float rotation[12]; /* Original actor+d8 Y-rotation matrix. */
} MessiahAnimationPlayback;
typedef struct { uint8_t rotate; float radians; } MessiahAnimationTransitionEffect;
/* On success applies timing/body/model-dirty fields and emits the original
 * optional rotation and writes the actor rotation matrix when requested.
 * Does not perform selection, load resources, interpolate a pose, or implement
 * negative action types. -1 preserves state/effect on missing/invalid input. */
int messiah_animation_transition(MessiahAnimationPlayback *, const uint8_t *next_action,
    const MessiahActionAnimationGroup *next_group, uint16_t header_radius,
    int16_t header_offset, MessiahAnimationTransitionEffect *);
/* Actor-side positive SpawnAction service. Supplies a prepared matching action
 * and its groups, shared random snapshot and combined linked-actor class.
 * Previous action/ordinal are separate original actor fields +184/+16c.
 * 0 success (including original no-ops), -1 unsupported/missing service/data.
 * Constraint-bearing and negative-type actions require additional services and
 * fail explicitly. On errors actor/playback/random/previous/ordinal stay intact.
 * Selected resources must outlive current and previous playback references. */
int messiah_actor_spawn_action(MessiahActorInstance *, MessiahAnimationPlayback *,
    MessiahAnimationRandom *, uint32_t requested, const uint8_t *next_action,
    const MessiahActionAnimations *, uint32_t combined_class, uint16_t header_radius,
    int16_t header_offset, uint16_t *previous_action, uint8_t *ordinal);
/* Model animation inputs copied by4492d0. Previous group remains bound for
 * the update which clears playback.previous_group when blend_left is zero.
 * Blend is preserved if blend_left==0; previous_frame is an integer row. */
typedef struct {
    const MessiahActionAnimationGroup *first,*second;
    uint32_t packed_frame,second_frame;
    float blend;
} MessiahAnimationPoseBinding;
/* Copies model inputs and decrements positive blend_left. Rejects zero divisor
 * when blending; original would produce nonfinite output. Both outputs must
 * be disjoint; on failure unchanged. Does not evaluate poses or advance phase. */
int messiah_animation_pose_bind(MessiahAnimationPlayback *playback,
    MessiahAnimationPoseBinding *binding);
/* Local clock fields from4484cc..44873f, once per eligible actor update.
 * phase is signed during increment/comparison, speed is unsigned16.16.
 * State bit0x10000 suppresses this increment once and is then cleared.
 * On end, one wrap to group.range_start or hold at duration-1 is applied.
 * This is not a complete tick: the caller must apply emitted rotation and
 * constraint-release effects to world state, then run later event/pose stages.
 * No seconds/FPS conversion, linked actors, matrices or scripts are processed. */
typedef struct { uint32_t phase,state,core_flags;uint16_t events; } MessiahAnimationClock;
typedef struct { uint8_t ended,release_constraint;int16_t rotation_degrees; } MessiahAnimationClockEffect;
/* action points to52 validated bytes; both outputs disjoint, failure atomic. */
/* A NULL group preserves the clock and emits no effects; action may be NULL. */
int messiah_animation_clock_step(MessiahAnimationClock *clock,
    const MessiahActionAnimationGroup *group,const uint8_t *action,
    MessiahAnimationClockEffect *effect);
/* Query17: model node count selects own phase or original actor268 phase.
 * Returns signed high16 (actor16a), ignoring mask. Missing link fails only
 * for zero-node models. Does not recurse or require an active animation. */
int messiah_animation_frame_query(size_t node_count,uint32_t phase,
    const uint32_t *linked_phase,int32_t *value);
#endif
