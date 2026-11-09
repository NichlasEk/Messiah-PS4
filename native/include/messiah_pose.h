#ifndef MESSIAH_POSE_H
#define MESSIAH_POSE_H
#include "messiah_animation.h"
/* Original pose math467440/4670e0. Matrix is row-major3x3 followed byXYZ
 * translation, as used by the skeleton consumer4699e0. Finite inputs/results
 * required; zero quaternion rejected. Output unchanged on failure. Aliasing
 * supported by staging, unlike original direct writes. Return0/-1.
 * These primitives do not implement animation blending or complete poses. */
int messiah_pose_quaternion(const float xyzw[4],float matrix[12]);
int messiah_pose_compose(const float local[12],const float parent[12],float out[12]);
typedef struct {
    float start[3],end[3],previous_offset[3],current_offset[3];
} MessiahPoseCollisionFrame;
/* Coordinate stages462904..4629a5 and462a74..462acc for the ordinary
 * positive-radius actor branch. Caller supplies actual previous/current
 * orientation and runtime offset vector; translation is ignored. Prepare
 * yields collision-space endpoints. Finish takes the collision response and
 * yields actor-space endpoints, preserving original float roundtrip of start.
 * No branch selection, collision query, flags, gravity or actor commit here.
 * Finite used inputs/results required. Atomic output, input alias supported. */
int messiah_pose_collision_prepare(const float previous[3],const float current[3],
    const float offset[3],const float previous_orientation[12],
    const float current_orientation[12],MessiahPoseCollisionFrame *out);
int messiah_pose_collision_finish(const MessiahPoseCollisionFrame *frame,
    const float response[3],MessiahPoseCollisionFrame *out);
/* Original44c2d0: rotate old offset with previous orientation, add delta,
 * rotate new offset with current orientation, query between position+offset.
 * Callback owns collision/cache state and must return0 or an error; response
 * is used only when contacts is nonzero. On contact both positions become
 * response minus new rotated offset; on miss both positions stay unchanged.
 * Offset changes on either successful outcome. Finite inputs/results required.
 * Native errors preserve the three disjoint output arrays. Callback side
 * effects are caller-owned; this does not implement original cache handling. */
typedef int (*MessiahOffsetCollision)(void *context,const float start[3],
    const float end[3],float response[3],uint32_t *contacts);
int messiah_pose_offset_change(float offset[3],float previous[3],float current[3],
    const float delta[3],const float previous_orientation[12],
    const float current_orientation[12],MessiahOffsetCollision collision,void *context);
/* Original467220 shortest-path quaternion interpolation. Dot products near1
 * use linear weights; no input/output normalization or fraction clamping.
 * Finite extrapolation is supported, zero inputs follow original arithmetic.
 * Output atomic and may alias inputs. Exact x87 trig onx86; fallback elsewhere
 * is not bitwise verified. Return0/-1 for nonfinite input/result. */
int messiah_pose_interpolate(const float a[4],const float b[4],float fraction,float out[4]);
typedef struct {
    uint32_t packed_frame,row;
    float fraction,root[3];
} MessiahPoseFrame;
/* Frame selection/root sampling from4699e0. Clamp high16 by sequence.field0,
 * retaining the original low16 fraction for this evaluation even when the
 * stored packed_frame is clamped. Last frame extrapolates using rows1-row0.
 * Needs at least two rows: original's single-row overread is not emulated.
 * Does not interpolate node quaternions; sample them at returned row.
 * Returns0/-1, leaves output unchanged on failure; input views immutable.
 * Output must not overlap the sequence, its parts, or their borrowed bytes. */
int messiah_pose_frame(const MessiahAnimationSequence *sequence,uint32_t packed_frame,
    MessiahPoseFrame *out);
/* Stateful skeletal path of4699e0 without linked node overrides or bounds.
 * Nodes are prepared DCR records (140 bytes each); exactly one root at index0
 * and parent-before-child ordering are required. Animation flags are runtime
 * flags, not serialized field4. Optional second stream blends whole-row poses.
 * flags bit0 suppresses first delta and clears; bit2 also evaluates viewposes.
 * Other flags are preserved except bounds bit0x10000, which is unsupported.
 * All input/output regions must be disjoint; state and outputs are unchanged
 * on failure. memory_limit bounds temporary matrix storage. Return0/-1.
 * This does not advance animation time, skin vertices, or register actors. */
typedef struct {
    uint32_t flags,packed_frame,second_frame;
    float blend,previous_root[3],delta[3],world[12];
    float actor_height,frame_height;
} MessiahPoseState;
int messiah_pose_evaluate(const void *nodes,size_t nodes_size,size_t node_count,
    const MessiahAnimationSequence *first,uint16_t first_flags,float first_scale,
    const MessiahAnimationSequence *second,uint16_t second_flags,float second_scale,
    const float view[12],size_t memory_limit,MessiahPoseState *state,
    float *poses,size_t pose_floats,float *viewposes,size_t viewpose_floats);
/* Original46d6dc..46d750: scaled model header+8 divided by animation+4
 * interpreted as float. Resource scale itself is NOT the pose scale.
 * Reject missing/nonfinite or abs(animation height)<double1e-5; original logs
 * on the near-zero path. Output unchanged on error; return0/-1. */
int messiah_pose_animation_scale(float model_height,
    const MessiahAnimationSequence *sequence,float *out);
/* End-action rotation4485ef..4486d7: signed degrees -> float radians ->
 * original420b80 Y matrix, then4670e0(rotation,orientation). Writes both
 * actor orientation and last rotation; arrays must be disjoint. Zero degrees
 * is a no-op retaining BOTH arrays. Nonfinite/overlap errors are atomic.
 * Returns0/-1. This does not rotate the actor position or linked actors. */
int messiah_pose_end_rotation(int16_t degrees,float orientation[12],float rotation[12]);
typedef struct { float delta[3],position[3]; } MessiahRootMotion;
/* Original46d793..46d87e +467020: filter pose delta by animation flags,
 * add signed action motion(+0e/+10/+12)*double0.1 and actor+150 velocity,
 * rotate using orientation3x3 and add to position. Runtime actor+186 bit4000 suppresses
 * position update but still filters delta. Translation in matrix is ignored.
 * Caller supplies already-resolved signed motion fields. Stages atomically;
 * finite used inputs/results required. Does not run collision or gravity. */
int messiah_pose_root_motion(uint16_t animation_flags,uint16_t runtime_flags186,
    const int16_t motion[3],const float velocity[3],const float orientation[12],
    MessiahRootMotion *state);
/* Original461aa2..461aea selects orientation directly when action+6 is zero,
 * otherwise composes the STORED actor+d8 action rotation with orientation.
 * The action word is only a gate; do not recompute an angle on every update.
 * Finite inputs/results required, output atomic and may alias either input. */
int messiah_pose_action_transform(uint16_t action_rotation,
    const float orientation[12],const float stored_rotation[12],float out[12]);
/* Original4618b7..461a7b pending rotation stage. Nonzero delta composes
 * orientation, or alternate108 for type20 (initial copy if runtime186bit10 clear).
 * Always restores original orientation translation; player subtracts delta from
 * explicit camera7fdde8/ec/f0. Clears delta on application. Zero delta no-op.
 * Finite used inputs only; failures preserve all state. Mutable arrays must be
 * disjoint. Separate from a tick. */
int messiah_pose_apply_rotation(uint8_t type,uint16_t *runtime_flags,float delta[3],
    float orientation[12],float alternate[12],uint8_t is_player,float camera[3]);
#endif
