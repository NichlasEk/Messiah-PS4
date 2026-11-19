#ifndef MESSIAH_WORLD_ACTOR_H
#define MESSIAH_WORLD_ACTOR_H
#include "messiah_model_instance.h"
#include "messiah_model_loader.h"
#include "messiah_ai.h"
#include "messiah_action_animation.h"
#include "messiah_pose.h"
#include "messiah_scene_collision.h"
#include "messiah_scn.h"
#include "messiah_trigger_scene.h"
#include "messiah_interaction.h"
#include "messiah_runtime.h"
#include "messiah_game.h"
#include "messiah_keyboard.h"
#include "messiah_sound.h"
/* Native ownership container, not original list order or scheduler semantics. */
typedef struct MessiahWorldActors MessiahWorldActors;
const MessiahSceneObjectRegistry *messiah_world_scene_objects(const MessiahWorldActors *world);
int messiah_world_scene_objects_register(MessiahWorldActors *world,uint32_t scene,
    MessiahSceneObjectRegistration *objects,size_t count,size_t budget,size_t *added);
int messiah_world_scene_objects_remove(MessiahWorldActors *world,uint32_t scene);
/* Candidate gates plus angular ranking using owned registry/action category.
 * Origin/facing/mode and bounds are actual caller snapshots, not invented defaults. */
int messiah_world_scene_object_select(MessiahWorldActors *world,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,
    const float origin[3],const float facing[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim);
typedef struct { float point[3],radius,matrix[12]; } MessiahWorldObjectTarget;
/* Select and commit original selected-object effects4b72e3..4b7549.
 * Fresh aim.selected must be SIZE_MAX. reference is original stack28, distinct
 * from ranking origin. target.matrix translation is retained from shared frame.
 * Returns1 without changes when no object wins (other actor/no-target branches
 * must be dispatched separately),0 committed,negative error with no changes.
 * Resolves animation_source268 before changing either actor. No scheduling. */
int messiah_world_scene_object_interact(MessiahWorldActors *world,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,
    const float origin[3],const float facing[3],const float reference[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim,
    MessiahWorldObjectTarget *target);
/* Uses owned registry and actual prepared actor action_record[2]. Unknown
 * action returns-4 only for an object whose flags need its category. */
int messiah_world_scene_object_candidates(MessiahWorldActors *world,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,size_t budget,
    uint8_t *slots,size_t capacity,size_t *count);
/* Shared game state begins unknown. Explicit restore/set initializes counter;
 * advance is one original counter stage, never automatic per actor/script.
 * Read-only view lives until world destruction. Query28 uses this state only. */
const MessiahGameState *messiah_world_game(const MessiahWorldActors *world);
int messiah_world_ai_vision_set(MessiahWorldActors *world,uint8_t enabled);
int messiah_world_cheats_set(MessiahWorldActors *world,const uint32_t codes[3]);
int messiah_world_cheat_query(MessiahWorldActors *world,int16_t id,int32_t mask,int32_t *value);
int messiah_world_level_index_set(MessiahWorldActors *world,uint32_t index);
int messiah_world_script_flags_set(MessiahWorldActors *world,uint32_t flags);
int messiah_world_script_flag(MessiahWorldActors *world,uint16_t mode,int16_t bit);
int messiah_world_cheat_keys_set(MessiahWorldActors *world,uint32_t value);
int messiah_world_keyboard_prepare(MessiahWorldActors *world,const uint8_t mode[256],int32_t suppressed);
void messiah_world_input_axes(MessiahWorldActors *,float turn,float forward,float side);
int messiah_world_axis_query(const MessiahWorldActors *,int16_t id,float *value);
int32_t messiah_player_context_action(uint32_t actor_flags,uint32_t directions,uint8_t type,int has_item);
void messiah_world_input_step(MessiahWorldActors *,uint32_t buttons);
int messiah_world_input_query(const MessiahWorldActors *,int16_t query,int32_t mask,int32_t *value);
int messiah_world_keyboard_step(MessiahWorldActors *world,const uint8_t raw[256]);
int messiah_world_key_query(const MessiahWorldActors *world,int32_t index,int32_t *value);
int messiah_world_random_set(MessiahWorldActors *world,const uint32_t words[3]);
int messiah_world_scalar_random(MessiahWorldActors *world,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope);
int messiah_world_random_query(MessiahWorldActors *world,int32_t *value);
int messiah_world_camera_override_set(MessiahWorldActors *world,uint8_t value);
int messiah_world_bind_initiated(MessiahWorldActors *,const MessiahGameState *startup);
int messiah_world_script_initiated(MessiahWorldActors *,int16_t bit);
const float *messiah_world_ambient(const MessiahWorldActors *);
int messiah_world_set_ambient(MessiahWorldActors *,const double rgb[3]);
int messiah_world_begin_level_loop(MessiahWorldActors *);
int messiah_world_take_scene_sound_init(MessiahWorldActors *,int32_t *);
int messiah_world_counter_set(MessiahWorldActors *world,uint32_t counter);
int messiah_world_counter_advance(MessiahWorldActors *world);

typedef struct {
    uint64_t player,selected;
    float camera_actor_position[3];uint8_t camera_actor_position_valid;
} MessiahWorldPlayer;
/* Owned715398/5ce2cc handles, initially absent. Selection445000 marks the
 * old selected attached chain with header180 bit2 when header104 lacks bit10,
 * then clears bit2 on the requested chain and publishes both handles.
 * Both chains are validated before mutation, including missing links/cycles.
 * budget counts visited nodes across both traversals. 0/-1 invalid/-2 budget.
 * Does not implement possession, camera source gates or actor scheduling.
 * Native removal clears matching handles; no original teardown is implied. */
const MessiahWorldPlayer *messiah_world_player(const MessiahWorldActors *world);
int messiah_world_player_select(MessiahWorldActors *world,uint64_t handle,size_t budget);

/* Camera source tail4bfbdd..4bfc81: optional debug +/-69 actorY,
 * publish715f10 position, signed runtime17e eligibility, attached-player and
 * header0d==2 desired-pair override, then445000 selection. Does not compute
 * camera targets or move the actor's other position snapshots. Atomic errors;
 * debug flags are4fdb50,4fe1a6,4fe1a7. Properties must be external/disjoint. */
int messiah_world_camera_source_finish(MessiahWorldActors *world,uint64_t actor,
    uint8_t debug_enabled,uint8_t up,uint8_t down,MessiahCameraState *properties,size_t budget);

typedef struct {
    MessiahCameraUpdate update;
    MessiahCameraOrbit orbit;
    MessiahCameraTimeline timeline;uint8_t timeline_known;
    MessiahCameraControls script_controls; /* Owned4f89d8/7fdd80/7fdb18. */
    float euler[3];
    float view[12],planes[5][4];MessiahCameraProjection projection;
    int32_t width,height;uint8_t view_known,projection_known;
    float source_yaw;uint8_t source_yaw_known; /* Owned717c70 after player alignment. */
} MessiahWorldCamera;
/* Original270 list order and resolved160->2c->20 link; zero target means
 * absent AI/group/target. Explicit snapshot, never registry slot order. */
typedef struct { uint64_t actor,target; } MessiahWorldCameraLink;
/* Actual resolved7fddc8+9c,7fddbc and4f89c0[mode], supplied by host. */
typedef struct { float matrix[12],offset[3],angle; } MessiahWorldFixedCamera;
/* Explicit current player's original header160 and7fddac/yaw717c70 snapshot.
 * Alignment uses live player matrix. Terrain branch requires player_height
 * (actual player1b0) and ray service scoped to selected player's scene. Service
 * owns sticky collision state; callback side effects cannot be rolled back here. */
typedef struct {
    uint32_t player_header_flags;float yaw;uint8_t align_player;
    float player_height;MessiahCameraGroundRay ground_ray;void *ground_context;
} MessiahWorldLockedCamera;
typedef struct {
    int32_t mode;
    uint8_t fixed_smoothing,special_mode,alternative_bypass,hold_source,linked_lookup;
    uint8_t debug_enabled,debug_up,debug_down;
    float orbit_response;
    float detached_yaw,detached_angle;uint8_t detached_known; /*717c70,4f89c0[mode]*/
    const MessiahCameraTracks *tracks; /* Borrowed only during source call. */
    const MessiahWorldFixedCamera *fixed_source;
    const MessiahWorldLockedCamera *locked_source;
    const MessiahWorldCameraLink *links;size_t link_count;uint8_t links_known;
} MessiahWorldCameraSourceControls;
/* Explicit snapshot restore, not invented original defaults. View is NULL
 * until restored; source update owns follow/orbit/finish and actor selection.
 * Supports negative ordinary/held source and nonnegative fixed/detached source.
 * Detached state requires explicit yaw/angle and searches owned attached links. Fixed
 * source projection/planes consume previous known view and current position,
 * before orbit/finish. A known timeline supplies active/flags for source and
 * advance, overriding caller special-mode snapshots. Selected registry tracks are owned; otherwise caller tracks are borrowed.
 * Negative fixed_smoothing requires locked_source and live player. Player
 * terrain-oriented locked branch without ray service and linked-source lookup without a known ordered link snapshot return-4.
 * Missing player is an error only when active nonzero orbit needs its flags.
 * No collision, view recomputation or frame scheduling here. */
const MessiahWorldCamera *messiah_world_camera(const MessiahWorldActors *world);
int messiah_world_camera_restore(MessiahWorldActors *world,const MessiahWorldCamera *camera);
/* Publish actual717c70 updates without dropping sequence binding; finite yaw.
 * Once known, source uses this owned value before supplied fallback snapshots. */
int messiah_world_camera_yaw_set(MessiahWorldActors *world,float yaw);
/* Script15/16 and38 setters require restored camera state; no per-actor copy.
 * Pair setter also updates owned override distance. Script failure semantics
 * retain earlier successful commands, as for other world services. */
/* Activation values after actual scene/record selection and camera-mode
 * transition. Main-camera snapshot explicit, not assumed same as owned camera.
 * Track registry/name lookup and449c70 mode transition remain caller work. */
int messiah_world_camera_timeline_begin(MessiahWorldActors *world,
    const float position_bounds[2],const float target_bounds[2],const MessiahCameraMotion *main_camera);
/* Immutable per-scene sequences copied from validated view. Unique nonzero
 * scene token required. Aggregate registry memory capped; freed with world.
 * Input bytes can be released after success. Atomic0/-1/-2 budget/-3 allocation. */
int messiah_world_camera_sequences_load(MessiahWorldActors *world,uint32_t scene,
    const Messiah3dx *view,size_t budget,size_t memory_limit);
/* AFTER caller applies original mode transition: selects from actor's scene,
 * saves current player's scene separately and begins owned playback. Requires
 * restored camera and selected player. Original script cache remains caller work.
 * Bound tracks override source.controls.tracks. Restore or raw timeline_begin
 * detaches binding; expiry retains it. Errors preserve binding/state/outputs. */
int messiah_world_camera_sequence_begin(MessiahWorldActors *world,uint64_t actor,
    const uint8_t *name,size_t name_size,size_t *index,uint8_t *matched,
    const MessiahCameraMotion *main_camera,size_t budget);
/* Composed type60 activation after operand/cache resolution. Mode snapshot
 * belongs to caller and must be used for subsequent source/advance calls.
 * Uses live player type and OLD owned timeline active when known; main camera
 * snapshot and other mode gates remain explicit. Publishes sound6 request for
 * caller audio service. Mode0 reset updates owned Euler/desired angle too.
 * All outputs and world binding remain unchanged on failure. No VM cache yet. */
int messiah_world_camera_sequence_activate(MessiahWorldActors *world,uint64_t actor,
    const uint8_t *name,size_t name_size,size_t *index,uint8_t *matched,
    const MessiahCameraMotion *main_camera,MessiahCameraModeState *mode,
    const MessiahCameraModeControls *controls,uint8_t *sound6,size_t budget);
/* Persistent type60 cache keyed by stable command token supplied by program
 * owner, NOT actor identity or raw borrowed pointer. Duplicate token rejects.
 * Owns copied name; successful match caches ordinal and releases name. Misses
 * retain name and original ordinal; failures preserve cache. Shared across
 * actors using that token. All storage freed with world. Separate aggregate
 * command memory cap. Original CMP is never modified. VM host maps op->token. */
/* Resource identity occupies high32 bits; serialized operation offset low32.
 * Resource IDs must remain unique for world lifetime; shared programs from one
 * CMP use SAME resource ID. Caller owns this namespace, not actor IDs.
 * Batch-load all type60 operations of validated program, with shared traversal
 * budget and aggregate command memory cap. Duplicate tokens reject; failure
 * rolls back the whole batch, preserving prior cached commands. */
int messiah_world_camera_command_token(uint32_t resource,size_t offset,uint64_t *token);
int messiah_world_camera_program_load(MessiahWorldActors *world,uint32_t resource,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,size_t budget,size_t memory_limit);
int messiah_world_camera_command_load(MessiahWorldActors *world,uint64_t token,
    const uint8_t *op,size_t size,size_t budget,size_t memory_limit);
int messiah_world_camera_command_run(MessiahWorldActors *world,uint64_t actor,uint64_t token,
    const MessiahCameraMotion *main_camera,MessiahCameraModeState *mode,
    const MessiahCameraModeControls *controls,uint8_t *sound6,size_t budget);
int messiah_world_camera_command_state(const MessiahWorldActors *world,uint64_t token,
    size_t *index,uint8_t *name_pending,size_t budget);
int messiah_world_camera_sequence_binding(const MessiahWorldActors *world,
    uint32_t *record_scene,uint32_t *player_scene,size_t *index);
/* Requires known timeline; preserves all state except selected flags/step. */
int messiah_world_camera_timeline_control(MessiahWorldActors *world,
    int32_t selector,int32_t mode,uint32_t value);
int messiah_world_camera_pair(MessiahWorldActors *world,uint8_t type,float distance,float angle);
int messiah_world_camera_clearance_set(MessiahWorldActors *world,float value);
/* Source update with real terrain collision service. Resolves OLD player's
 * scene token against registry owners; stages shared carry until source and
 * finish succeed. Non-terrain paths delegate source without collision access.
 * Actor budget separate from scene lookup/per-query budget. Scratch expendable.
 * Initial serialized poses/materials only, as world_move; no dynamic cache. */
int messiah_world_camera_source_collision(MessiahWorldActors *world,uint64_t actor,
    const MessiahWorldCameraSourceControls *controls,size_t actor_budget,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace);
int messiah_world_camera_source(MessiahWorldActors *world,uint64_t actor,
    const MessiahWorldCameraSourceControls *controls,size_t budget);

typedef struct {
    float fraction,normal[3];
    uint32_t response_marker;
    float start[3];
    uint32_t contacts;
    float scale; /* Shared5b1968, including previous actor query scale. */
} MessiahWorldCollisionCarry;
/* Original shared sticky query fields plus last-query start/contact count.
 * Shared by actors in this registry, not per-actor history. These are only
 * represented query fields only, not all original collision globals/cache.
 * Read-only view valid until registry destruction; successful actor collision
 * stages replace it, failed stages preserve it. External scene queries must
 * eventually use the same world context before full scheduler integration. */
const MessiahWorldCollisionCarry *messiah_world_collision_carry(const MessiahWorldActors *world);
/* Owned collision/motion/property stage. Caller has applied actual source
 * and pre-collision overrides. Uses shared world query carry and live player
 * flags and owned interpolation; controls.motion actor flags/presence and
 * interpolate are ignored. Atomically commits
 * owned camera, carry, flags and snap; workspaces are expendable on error.
 * No implicit source recomputation, frame scheduling or view/projection. */
int messiah_world_camera_advance(MessiahWorldActors *world,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahCameraUpdateControls *controls,
    uint32_t *flags,uint8_t *snapped);
/* Original44405e/44406b and47ac50/47ac58 order: advance, then420820 view.
 * Uses post-motion/post-translation camera positions and explicit camera88 up.
 * Commits camera including view_known, carry and outputs only if BOTH succeed.
 * Existing projection/planes are preserved (original source builds them earlier).
 * No source recomputation, scene selection, renderer or full frame implied. */
int messiah_world_camera_advance_view(MessiahWorldActors *world,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahCameraUpdateControls *controls,
    const float up[3],uint32_t *flags,uint8_t *snapped);
typedef struct {
    MessiahWorldCameraSourceControls source;
    MessiahCameraUpdateControls update;
    const float *up; /* Actual camera88, three floats. */
    size_t actor_budget;
    uint16_t *rollback_flags;size_t rollback_capacity;
} MessiahWorldCameraFrame;
/* Source -> collision/motion -> view in original444051/44405e/44406b order.
 * rollback_flags needs world slot capacity entries; caller-owned scratch must
 * not overlap world, inputs or outputs. No per-frame allocation. Real terrain
 * queries replace any supplied ground callback; external callbacks never run.
 * Source owns shared mode/fixed_smoothing/special/alternative/debug controls;
 * conflicting update copies are ignored. Script interpolation remains owned.
 * Restores camera, player selection, caller position, all actor header flags,
 * and collision carry on ANY failure. Scratch is expendable. This is camera
 * orchestration only, not actor simulation, scene activation or rendering. */
int messiah_world_camera_frame(MessiahWorldActors *world,uint64_t actor,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahWorldCameraFrame *frame,
    uint32_t *flags,uint8_t *snapped);
typedef struct MessiahWorldActionResource MessiahWorldActionResource;
typedef struct { uint64_t handle;uint8_t kind; } MessiahWorldAIContact;
typedef struct {
    MessiahActorInstance actor;
    MessiahSoundSpeech speech; /* Actor+16e ID and+16d countdown. Owned actor
                               * state, independent of audio-device lifetime. */
    MessiahActorPosition position;
    /* Original1a0/1a8 and6c. Allocation initializes zero; body Y is live
     * actor.core.body_offset. Possession must copy the complete body geometry. */
    float body_offset_xz[2],trigger_normal[3];
    float feet_offset_xz[2]; /* Original1ac/1b4, constructor zero; Y is core.feet_offset. */
    float nearby_offset[3];uint8_t nearby_offset_valid; /* original54, explicit snapshot */
    uint64_t attached_next; /* Original230. Speech countdown traversal implemented;
                            * other attached-chain update stages remain pending. */
    uint64_t animation_source; /* Original268, zero absent; explicit link, no population implied. */
    uint64_t model_orientation_source; /* Original model+4c -> actor78 binding.
                                       * Evaluated explicitly without advancing actor clock. */
    uint16_t attachment_mode; /* Original actor224, low16 attachment argument. */
    uint32_t selected_object_scene,selected_object; /* Original240, scene-local identity. */
    uint32_t runtime_field138; /* Original138, cleared on linked actor by object interaction. */
    uint64_t nearby_selected; /* original23c, zero absent */
    MessiahAIAim aim; /* original248 position and254 angle, allocation zero */
    MessiahAIState ai;
    MessiahWorldAIContact ai_contacts[20];size_t ai_contact_count;
    uint16_t ai_object_range;uint8_t ai_category,ai_sight_bone;
    MessiahAITimers ai_timers; /* Owned capacity, preserved across script runs. */
    MessiahModelInstance *model_instance;
    uint32_t scene,serial;
    float orientation[12],action_rotation[12],effective_orientation[12];
    float previous_orientation[12]; /* Original+a8; allocation-stage zero snapshot. */
    uint32_t previous_core_flags; /* Original+0c. */
    MessiahWorldActionResource *action_resources; /* Owned resource cache. */
    size_t action_resource_bytes;
    uint16_t previous_action,header_radius;int16_t header_offset,header_health;
    MessiahActionAnimations animations; /* Current cache view; archive bytes borrowed. */
    uint8_t action_record[52],animation_ordinal,animation_ready;
    size_t selected_group;
    float animation_scale;
    MessiahAnimationPlayback playback;
    MessiahAnimationPoseBinding pose_binding;
    MessiahPoseState pose;
    float *poses; /* Owned node_count*12 matrices, replaced on successful update. */
    size_t pose_count;
    uint32_t pose_updates;
    uint16_t animation_events; /* Diagnostic mirror after clock update. Original
                               * +180 lives in actor.core.header_flags; queries
                               * and subsequent clocks must use that field. */
    uint16_t runtime_flags186; /* Mutable actor+186, distinct from core.header_flags(+180). */
    float rotation_alternate[12]; /* Original108; parented spawn or type20 rotation stage initializes it. */
    float rotation_delta[3]; /* Original60/64/68, accumulated then applied by orientation stage. */
    float animation_velocity[3]; /* Original actor+150, initialized zero. */
    float physical_velocity[3]; /* Original actor+13c; survives finish_motion. */
    float requested_position[3]; /* Post-pose target; collision not yet applied. */
    MessiahCollisionMove movement; /* Last successful sphere collision stage. */
    MessiahCollisionMove ground_movement,ground_ray;
    int16_t ground_distance; /* Original+176. */
    float ground_plane[4]; /* Original model-instance+7c plane. */
    uint8_t ground_ray_used;
    MessiahActorContactState contact;
    uint32_t contact_flags;
    float contact_fraction;
    uint8_t contact_count;
} MessiahWorldActor;
/* Caller resolves actor234 to this actual scene and its owned trigger set.
 * Validates scene token and player handle; uses live core radius/body Y,
 * body X/Z, position18, previous3c and orientation80/8c/98. Updates core8,
 * actor188 and trigger normal6c even for a partially completed pass.
 * Camera selection must belong to this scene; cross-scene restoration remains
 * caller work. Does not create scene state, advance time or execute playback. */
int messiah_world_actor_check_triggers(MessiahWorldActors *world,uint64_t actor,
    uint64_t player,uint32_t scene_token,MessiahTriggerScene *scene,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float target[3],
    const MessiahTriggerObjectBindings *objects,size_t budget,MessiahTriggerSceneReport *report);
/* Fixed capacity; registry_limit bounds its allocation. Each spawn separately
 * bounds locals + private model allocation with actor_limit. No total-world
 * asset budget implied. 0 success,-1 invalid,-2 capacity/budget,-3 allocation.
 * Outputs unchanged on failure. */
int messiah_world_actors_create(size_t capacity,size_t registry_limit,MessiahWorldActors **out);
/* Original463020..463058 speech countdown stage over actor230 chain. One actor
 * update, not a whole frame. Validates the complete chain before mutation;
 * zero root/unknown link returns-1, cycles/exhausted budget return-2.
 * Does not move audio cursors, tick other actors or perform possession. */
int messiah_world_actor_step_speech(MessiahWorldActors *world,uint64_t root,size_t budget);
typedef struct { uint64_t *handles;size_t count; } MessiahWorldActiveList;
/* Supplied original ordered lists5d25b0/5d25b4, not registry slot order. Lists
 * remain caller-owned and are updated on success. Full actor count <=budget.
 * Atomic validation/allocation errors, -4 for unimplemented player release.
 * Lists must not overlap each other or world memory. No possession/body-copy
 * or linked pose evaluation. Negative mode stores a reference, not a matrix copy. */
int messiah_world_actor_attach(MessiahWorldActors *world,uint64_t parent,uint64_t child,
    int32_t mode,int32_t player_attachment,MessiahWorldActiveList active[2],size_t budget);
void messiah_world_actors_destroy(MessiahWorldActors *world);
/* One optional native audio ownership sink. Every successful removal publishes
 * its live handle before releasing it; destruction publishes each live handle
 * then0 to invalidate the sink's world pointer. Callback must not mutate world.
 * Install returns-1 if another sink is already installed. Clear requires the
 * same context token; NULL callback unregisters. No original-engine ABI claim. */
int messiah_world_audio_sink(MessiahWorldActors *world,void *context,
    void (*removed)(void *context,uint64_t handle));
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
/* Known constructor pose/parent stages for a script-created actor. Parent0
 * means absent. NULL matrix inherits parent orientation, or identity without
 * parent; NULL angles mean zero pending rotation. Type8 inherits parent268.
 * Header class104 bit10 with a type20 parent source resets both matrices and
 * clears the source link. Inputs are the already resolved constructor args:
 * caller must perform player/view override and preallocation collision first.
 * As with standalone spawn, no action/activation/attachment-list lifecycle is
 * implied. Invalid/stale parent/source or nonfinite transforms fail atomically.
 * Output handle and registry unchanged on failure. Models remain borrowed. */
int messiah_world_actor_spawn_parented(MessiahWorldActors *world,const uint8_t *cmp,
    size_t size,int32_t actor_id,const MessiahModel *model,unsigned quality,
    uint32_t scene,uint32_t serial,const float spawn[3],uint64_t parent,
    const float matrix[12],const float angles[3],size_t actor_limit,uint64_t *handle);
/* Load a private owned model and run the known parented constructor stages.
 * Registry owns model until removal/destruction; callers must not destroy it.
 * Provider callbacks must not mutate this registry or CMP. Failure releases
 * resources and preserves output/count. A full registry fails before file I/O.
 * model_limit and actor_limit bound separate operations, not total memory.
 * No action preparation, activation/list insertion or script execution yet. */
int messiah_world_actor_load(MessiahWorldActors *world,const uint8_t *cmp,size_t size,
    int32_t actor_id,unsigned quality,uint32_t scene,uint32_t serial,
    const float spawn[3],uint64_t parent,const float matrix[12],const float angles[3],
    unsigned depth,unsigned options,size_t model_limit,size_t actor_limit,
    MessiahModelRead read,MessiahModelRelease release,void *context,uint64_t *handle);
/* Borrowed state valid until this actor is removed or registry destroyed.
 * Owning members (variables.data/model_instance/animations/poses) must not be
 * replaced/freed. Keep animation resource metadata and archive bytes immutable. */
MessiahWorldActor *messiah_world_actor_get(MessiahWorldActors *world,uint64_t handle);
int messiah_world_actor_remove(MessiahWorldActors *world,uint64_t handle);
typedef struct { MessiahAIWorkQueue queue;uint32_t random_state;uint8_t ready; } MessiahWorldAI;
/* Read-only borrowed scheduler view, including its queue entries. */
const MessiahWorldAI *messiah_world_ai(const MessiahWorldActors *world);
/* Explicit one-time scheduler initialization; CRT seed is separate from animation
 * RNG. Timer reserve may grow an actor's table while preserving all deadlines.
 * Limits bound requested allocation bytes. No actor/game counters are advanced. */
int messiah_world_ai_prepare(MessiahWorldActors *world,size_t capacity,uint32_t seed,size_t limit);
int messiah_world_actor_reserve_ai_timers(MessiahWorldActors *world,uint64_t handle,size_t capacity,size_t limit);
typedef int (*MessiahWorldAISearchRun)(void *context,uint64_t handle,int32_t interval);
/* Search service must leave its state unchanged on failure, must not access or
 * mutate scheduler/timers, remove actors, or invoke this scheduler recursively.
 * It may commit actual perception results on success. Queued requests are only
 * accepted work; host must later call work_step with actual AI-list membership. */
int messiah_world_actor_check_target(MessiahWorldActors *world,uint64_t handle,
    const MessiahScriptTargetCheck *request,MessiahWorldAISearchRun run,void *context,
    MessiahAITargetSchedule *out);
/* Process oldest work, dropping removed actors or actors absent from supplied
 * live AI list. 1 empty,0 removed/executed,-1 invalid/service failure,-2 budget.
 * Errors preserve queue. No implicit scene population or tick cadence. */
int messiah_world_ai_work_step(MessiahWorldActors *world,const uint64_t *live,size_t count,
    size_t budget,MessiahWorldAISearchRun run,void *context);
typedef struct {
    const MessiahCollisionScene *scenes;size_t scene_count,scene_budget;
    MessiahSceneMoveConfig config;
    MessiahCollisionWorkspace *scene_workspace,*object_workspace;
} MessiahWorldAISight;
/* Probe Call0 against actual ordered actors and explicit scene registry. Uses
 * live AI160/168, type, position and orientation, and real kind1 world ray.
 * Output and shared collision carry commit together on success. No candidate
 * or blocked ray is a completed no-effect probe; ready1 still requires actual
 * interaction effects. No actor attachment/counter mutation or population.
 * budget bounds snapshot/validation work; memory_limit bounds snapshot bytes.
 * Each collision traversal uses the separate supplied sight budgets. */
int messiah_world_actor_foot_ray(MessiahWorldActors *,uint64_t actor,const MessiahWorldAISight *,
    const float start[3],const float end[3],uint32_t *flags,uint32_t *material);
int messiah_world_actor_interaction_probe(MessiahWorldActors *world,uint64_t observer,
    uint64_t player,const uint64_t *ordered,size_t count,int16_t type_mask,
    const MessiahWorldAISight *sight,size_t budget,size_t memory_limit,
    MessiahInteractionProbe *out);
/* Live perception snapshot from explicit actor order and AI/object traversal
 * indices. parent/target are indices or SIZE_MAX. Uses actual positions, poses,
 * header metadata and action noise. Services evaluate original sight angle and
 * static-world rays with staged shared collision carry. Successful search commits
 * owned handle contacts, AI flags/counters and all seen bytes together; failures
 * preserve actors/carry. It discovers contacts, not a current-target assignment.
 * Scratch memory/validation/traversal and each ray are bounded independently.
 * Requires configured sight services even when this search happens to cast no ray.
 * No dynamic collision cache/platform or original list population is implied. */
int messiah_world_actor_search(MessiahWorldActors *world,uint64_t handle,
    const uint64_t *actors,size_t count,const size_t *ai_order,size_t ai_count,
    const size_t *object_order,size_t object_count,size_t parent,size_t target,
    int32_t interval,const MessiahWorldAISight *sight,size_t budget,size_t memory_limit);
typedef struct { uint32_t header_class,type,rank; } MessiahWorldNearby;
/* Shared original result globals, initial zero snapshot. No pointers. */
const MessiahWorldNearby *messiah_world_nearby(const MessiahWorldActors *world);
/* Explicit original actor54 snapshot; constructor/pose update currently do not
 * establish its full lifecycle. Required for eligible nearby candidates. */
int messiah_world_actor_set_nearby_offset(MessiahWorldActors *world,uint64_t handle,const float offset[3]);
/* Caller supplies actual ordered AI-list handles. Uses owned offset snapshots;
 * commits shared result and observer selected handle atomically. Miss preserves
 * result. Disabled request clears globals without needing a list. No assignment
 * to AI target1c. budget bounds snapshot validation and original search separately. */
int messiah_world_actor_nearby(MessiahWorldActors *world,uint64_t handle,
    const uint64_t *ordered,size_t count,const MessiahScriptNearby *request,size_t budget,size_t limit);
/* Explicit original traversal order and links; indices refer to this array,
 * SIZE_MAX means absent. Handles must be distinct live actors. This snapshot
 * must contain initialized AI actors, matching the original AI list.
 * Caller supplies actual list membership/links, not inferred registry order. */
typedef struct { uint64_t handle;size_t attached_next,group_next; } MessiahWorldAILink;
/* Updates live AI and any target counter reset together, using live positions,
 * flags and health plus constructor header health. budget bounds descriptor
 * validation and each original traversal; memory_limit bounds scratch arrays.
 * 0 success,-1 invalid,-2 budget/capacity,-3 allocation. Errors leave actors
 * unchanged. No target acquisition or implicit actor/script scheduling. */
int messiah_world_actor_update_ai(MessiahWorldActors *world,uint64_t handle,
    const MessiahWorldAILink *links,size_t count,size_t target,size_t group_target,
    size_t budget,size_t memory_limit);
/* Call9 helper over live owned AI contacts; target is explicit AI+1c handle,
 * zero absent. Uses AI+38 for a present target; no acquisition is implied. */
int messiah_world_actor_aim(MessiahWorldActors *world,uint64_t handle,
    uint64_t target,int32_t mask,size_t budget);
/* Positive SpawnAction with owned cached resources retained for blend references.
 * Uses the same immutable CMP/archive as preparation; limit bounds total cached
 * resource storage when allocating a new entry. Errors preserve actor/RNG. No-op requests need no resources.
 * Negative actions/constraints remain unsupported; no sounds/events dispatched. */
int messiah_world_actor_spawn_action(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *cmp,size_t size,uint32_t requested,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t limit);
/* Prepare current-action resources once, using a validated CMP action entry.
 * Copies the action record; archive bytes must outlive the actor. Consumes the
 * caller's RNG only on success. combined_class includes linked actors supplied
 * by caller. Budget bounds arrays. No action transition, frame advance or pose
 * evaluation. Initializes explicit phase0/no-blend/first-delta-suppressed
 * playback snapshot, not full original constructor or scheduler state. Missing match/model skeleton mismatch rejects atomically.
 * Same error codes as spawn; actor and RNG unchanged on failure. */
int messiah_world_actor_prepare_animation(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *cmp,size_t size,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t memory_limit);
/* Persistent unlinked clock->binding->pose stage for a prepared actor.
 * Commits phase, local state/core flags/events, orientation/rotation, pose and
 * matrices together. Constraint release needs world-link services and returns
 * -4 before commit. Action-relative transform uses the stored action rotation. Position, scripts, collision and actor counters untouched.
 * Host chooses eligibility/cadence; this is NOT a complete game tick.
 * memory_limit bounds additional output + evaluator scratch, excluding previous
 * retained poses/assets. 0 success,-1 invalid,-2 budget,-3 allocation,-4 missing
 * service. On any failure all actor state and previous poses remain unchanged.
 * Pose matrices include current position; actor scale/view transforms pending. */
/* Call126/450120: reset offset Z only when abs(Z)>double0.0001.
 * Collision service is required only for that branch and owns scene/cache
 * processing. On success commits offset and contact-corrected position18/30.
 * Missing service returns-4; no implicit empty scene. */
int messiah_world_actor_reset_offset(MessiahWorldActors *world,uint64_t handle,
    MessiahOffsetCollision collision,void *context);
/* Explicit4618b7 orientation stage; caller supplies player identity and known
 * camera7fdde8/ec/f0 when player has nonzero pending rotation. No full tick. */
int messiah_world_actor_apply_rotation(MessiahWorldActors *world,uint64_t handle,
    uint8_t is_player,float camera[3]);
int messiah_world_actor_update_pose(MessiahWorldActors *world,uint64_t handle,
    size_t memory_limit);
/* Evaluate an attached model's prepared animation against its live bound
 * actor78 matrix (full transform, including translation). No clock/blend advance,
 * action rotation, root-motion application or child-position override. Produces
 * ordinary owned poses consumable by skinning. Original temporary Y-height
 * round-trip is published to the source matrix. Atomic native failures.
 * Bone overrides and full attachment/frame/render scheduling remain pending. */
int messiah_world_actor_evaluate_bound_pose(MessiahWorldActors *world,uint64_t handle,
    size_t memory_limit);
/* Post-pose physical motion448a20 for type bit20 only. Uses copied action
 * flags, core gravity/terminal velocity and persistent physical_velocity;
 * updates requested_position/velocity/core flags together. Other actor types
 * require ground-response services and return-4. Requires prepared animation.
 * No collision/actual-position commit, global cache effects or eligibility. */
int messiah_world_actor_apply_type20_motion(MessiahWorldActors *world,uint64_t handle);
/* Static-world non-type20 physical stage: damp X/Z, query ground sphere,
 * run fallback1000-unit point ray if required, then apply ground response.
 * Caller resolves original actor+234 scene to selected index or SIZE_MAX.
 * Requires kind0/mode1/iterations1 and positive feet radius. scene_budget
 * applies separately to each of the at most two world queries. Actionbit10
 * needs original shared collision snapshot and returns-4; type20 also returns-4.
 * Commits physical velocity/target/core flags/state/distance/plane and query
 * snapshots together. No actual-position commit, dynamic-platform correction,
 * script association publication, scene activation or complete tick implied.
 * Scratch may change on failure; actor/poses remain unchanged. */
int messiah_world_actor_apply_ground_motion(MessiahWorldActors *world,uint64_t handle,
    const float offset[3],const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace);
/* Ordinary positive-feet-radius branch462904..462acc only. Caller selects
 * eligibility and supplies the real offset(+1ac),
 * active scene registry and requested_position (pose/motion target).
 * Requires config kind0/mode1/iterations5. Searches all registry scenes.
 * Commits resolved position[0], roundtripped position[2], core response flags
 * and collision snapshot atomically. Requested target remains available.
 * Does not advance history, apply gravity, publish associations to scripts,
 * handle special linked objects, update poses or run a complete actor tick.
 * Returns0 or underlying negative error; actor/owned poses unchanged on error.
 * Inputs/workspace must not overlap actor storage. */
int messiah_world_actor_collide_sphere(MessiahWorldActors *world,uint64_t handle,
    const float offset[3],
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace);
/* End-of-update history46209d..462182: clear temporary velocity, clear
 * header180 bit4, capture core flags, shift position[2] to[3] and[0] to[2],
 * copy current orientation to previous_orientation. Caller invokes once after
 * response/publication services finish. No counters, scripts or eligibility
 * decisions; failed handle leaves state unchanged. This is not a game tick. */
int messiah_world_actor_finish_motion(MessiahWorldActors *world,uint64_t handle);
/* Actor-local contact publication after collision and before finish_motion.
 * Publishes shared normal/start/fraction/count, snapshots coreflags and sets
 * state20 for core04000000. Ground stage supplies query26 material snapshot.
 * No cache association, type20 world-object flag mutation or4cd1e0 callback.
 * Atomic actor update; shared collision state stays unchanged. */
int messiah_world_actor_publish_contact(MessiahWorldActors *world,uint64_t handle);
/* Original query63: follow source268 until first type8; its header flag2
 * suppresses view result. Otherwise negative view mode ->0, nonnegative ->
 * mode+1 with32-bit wrap. Mode4f89d0 is an explicit snapshot, not inferred.
 * Reject stale/cyclic links; output unchanged on error. */
int messiah_world_actor_view_query(MessiahWorldActors *world,uint64_t handle,
    int32_t view_mode,int32_t *value);
int messiah_world_actor_frame_query(MessiahWorldActors *world,uint64_t handle,int32_t *value);
/* Query23 ignores mask, sign-extends live ground_distance176 (allocation zero). */
int messiah_world_actor_collision_query(MessiahWorldActors *world,uint64_t handle,
    int16_t query,int32_t mask,int32_t *value);
/* Execute a caller-loaded program against this actor's owned locals/model,
 * supplied mutable globals and live actor/contact queries. Unknown queries and
 * other engine services delegate to external with its ORIGINAL context; missing
 * services fail. Linked Direction42..44/State44 also need external services.
 * Contact18/44/26 and shared game query28 never fall back to external snapshots. ActorFlag and
 * unlinked Direction/State mutate this actor directly. CallSub inherits the same
 * binding and instruction budget. External callbacks must not remove this
 * actor or replace owned storage. Program/CMP/globals must remain alive.
 * Like the underlying VM, failure may follow committed earlier script writes;
 * this is not a transaction or complete tick. No counter advancement/physics/activation.
 * Caller selects the actual program and supplies all needed world services. */
/* Per-run host state for default type60 service. Program's camera commands
 * must already be registered for resource. Mode is updated in place and must
 * drive subsequent source/advance. Main-camera snapshot is borrowed for run.
 * When audio_available is set, sound6 sink is required; it accepts the verified
 * sound6/volume100 request (no implicit playback). Sink must not mutate world.
 * camera_budget bounds each command separately from VM instruction budget. */
typedef struct {
    uint32_t resource;
    const MessiahCameraMotion *main_camera;
    MessiahCameraModeState *mode;
    const MessiahCameraModeControls *controls;
    size_t camera_budget;
    void (*sound6)(void *context);void *sound_context;
} MessiahWorldCameraScript;
/* Like run_script, with default owned type60 cache/activation. Explicit external
 * camera_sequence callback takes precedence. Earlier successful script commands
 * stay committed on later failure. NULL camera preserves legacy behavior. */
int messiah_world_actor_run_script_camera(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,
    MessiahActorVariables *globals,const MessiahScriptCalls *external,
    const MessiahWorldCameraScript *camera,size_t *budget,MessiahScalarRun *report);
int messiah_world_actor_run_script(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,
    MessiahActorVariables *globals,const MessiahScriptCalls *external,
    size_t *budget,MessiahScalarRun *report);
size_t messiah_world_actor_count(const MessiahWorldActors *world);
#endif
