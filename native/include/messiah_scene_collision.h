#ifndef MESSIAH_SCENE_COLLISION_H
#define MESSIAH_SCENE_COLLISION_H
#include "messiah_3dx.h"
#include "messiah_collision.h"
#include "messiah_camera.h"
/* Test one decoded face in its serialized initial pose. No scene traversal,
 * material filtering, moving-object pose, edge/vertex tests or actor response.
 * Object token is caller-owned, never a serialized pointer. Triangle runtime
 * metadata defines indices/sentinel/local normal; unspecified bytes are zero.
 * Quads retain the original 68-byte record. Return 1 hit, 0 miss, -1 failure;
 * failure/miss preserves sweep/contact state. */
int messiah_scene_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,MessiahCollisionSweep *sweep,MessiahCollisionFace *face);
/* Same isolated initial-pose face query with the original material predicate,
 * using local serialized texture properties. Runtime texture remapping and
 * script property changes are not applied. Missing/out-of-range material fails.
 * Return 0 also covers a material-filtered polygon; states remain unchanged. */
int messiah_scene_material_face(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    uint32_t object,int32_t query_kind,uint8_t mode,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face);
typedef struct {
    MessiahCollisionNode *nodes;
    size_t node_capacity;
    size_t *stack;
    size_t stack_capacity;
    uint16_t *candidates;
    size_t candidate_capacity;
} MessiahCollisionWorkspace;
/* Query one object's serialized tree, then filtered faces in original leaf
 * order. Sphere is explicitly object-local; sweep coordinates are world-space.
 * Caller is responsible for a sphere covering its sweep. No inverse transform
 * or sphere construction is guessed. Separate traversal/face budgets are hard
 * limits. Scratch buffers are caller-owned and may change on error.
 * Returns 1 hit, 0 no face hit, -1 invalid, -2 capacity/budget. Sweep/contact
 * commit only on success with a hit; errors discard all tentative hits.
 * Does not include scene-level object selection, moving poses or edge tests. */
int messiah_scene_object_faces(const Messiah3dx *view,uint32_t mesh,uint32_t object,
    const float local_center[3],float local_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *workspace,size_t node_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face);
/* Initial-pose scene face query. Scene candidates run in reverse tree order;
 * object flags 0x4200 are excluded. Object tokens in contacts are mesh index+1.
 * Sphere is world-space and must cover the sweep. Scene and object workspace
 * buffers must be disjoint. node_budget applies to each traversal, face_budget
 * to each object, object_budget to the complete scene candidate list.
 * Same return/state semantics as object_faces. No edge/vertex or response. */
int messiah_scene_faces(const Messiah3dx *view,const float world_center[3],
    float world_radius,int32_t query_kind,uint8_t mode,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    size_t node_budget,size_t object_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face);
typedef struct {
    float center[3],radius,response_scale; /* World sphere and original response scale. */
    uint32_t owner;
    int32_t kind;
    uint8_t mode; /* Nonzero enables boundary contacts and material override. */
} MessiahSceneContactQuery;
/* Initial serialized pose/material combined contact. Association material is
 * local texture index+1, object is mesh index+1, owner is caller query token.
 * Runtime global material remapping/pose mutation is not performed. */
int messiah_scene_polygon_contact(const Messiah3dx *view,uint32_t mesh,uint16_t leaf,
    const MessiahSceneContactQuery *query,MessiahCollisionSweep *sweep,
    MessiahCollisionFace *face,MessiahCollisionAssociation *association);
/* Bounded whole-scene face/boundary query, using the same workspace/budget
 * contracts as scene_faces. All three output states commit only on successful
 * hit. This tests contacts only, without movement response. */
int messiah_scene_contacts(const Messiah3dx *view,const MessiahSceneContactQuery *query,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    size_t node_budget,size_t object_budget,size_t face_budget,
    MessiahCollisionSweep *sweep,MessiahCollisionFace *face,MessiahCollisionAssociation *association);
typedef struct {
    uint32_t owner;
    uint16_t owner_flags;
    int32_t kind;
    uint8_t mode;
    unsigned iterations;
    size_t node_budget,object_budget,face_budget;
} MessiahSceneMoveConfig;
/* Initial-scene bounded movement using combined contacts and original
 * response loop. Local material properties and supplied owner_flags accumulate
 * in result.material_flags. No dynamic poses/cache/actor initialization. */
/* Optional actor auxiliary state (the plain variant passes none).
 * Radius zero requires boundary mode zero.
 * All output states are preserved on error, including traversal failures. */
int messiah_scene_move_prepared(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state,MessiahCollisionMotion *motion,
    const MessiahCollisionDirection *initial);
int messiah_scene_move_motion(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state,MessiahCollisionMotion *motion);
int messiah_scene_move(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *state);
/* Execute an enabled actor ground check using explicit base/offset inputs.
 * Requires kind=0, mode=1, iterations=1, positive feet radius. Caller selects
 * the actor scene and applies the action flag gate before calling. Commits the
 * movement result and query-26 material snapshot together, including a valid
 * zero material on miss. Preserves angle fields/valid bits. Does not move the
 * actor itself or perform the remaining original ground-response logic.
 * Returns 0 on success, negative on error with both outputs unchanged.
 * Output objects and scratch buffers must not overlap. */
int messiah_scene_ground_check(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float base[3],const float offset[3],uint16_t feet_radius,
    MessiahCollisionMove *result,MessiahCollisionState *collision);
/* Single-scene sight ray using existing initial-pose collision. Requires
 * mode=0, iterations=1, kind=0 or1; radius/lower/input flags start at0.
 * Caller resolves the scene token (including global traversal) beforehand.
 * result and blocked commit together on success; blocked reflects original
 * ray hit flags, not a guessed distance/position comparison. No actor motion.
 * Serialized poses/materials only: dynamic objects/cache remain unsupported. */
int messiah_scene_sight_ray(const Messiah3dx *view,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float start[3],const float end[3],MessiahCollisionMove *result,int *blocked);
typedef struct {
    const Messiah3dx *view;
    uint32_t owner;
    uint16_t owner_flags;
    uint8_t enabled,loaded; /* original scene+0x16/+0x17 */
} MessiahCollisionScene;
/* Ordered registry represents original715320 scene list. SIZE_MAX selects
 * all scenes; otherwise selected is an index. Disabled/unloaded scenes skip.
 * A single shared sweep selects the nearest contact across all scenes before
 * one response; do not run independent movement responses per scene.
 * Initial serialized poses only. All entries need unique nonzero owner tokens.
 * config.owner/owner_flags are ignored in favor of registry entries. kind0/1,
 * mode0,iterations1 required. scene_budget bounds registry validation/traversal.
 * Outputs commit atomically; workspace is expendable. No dynamic scene cache. */
/* Multi-scene sphere movement: each response iteration queries all selected
 * enabled/loaded scenes against one shared nearest-contact sweep. Same registry
 * validation as world_sight_ray; scene_budget covers validation plus scene
 * visits across ALL iterations. mode enables boundaries; radius0 requires mode0.
 * Input/output follows scene_move, including atomic rollback on late errors.
 * Initial serialized geometry/materials only; no dynamic objects, cache or
 * special linked-object processing. config owner fields are ignored. */
int messiah_world_move(const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCollisionMove *result);
int messiah_world_sight_ray(const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float start[3],const float end[3],MessiahCollisionMove *result,int *blocked);
/* Transaction-local terrain-camera ray service. selected must identify the
 * actual player's scene; last carries original sticky query state between rays.
 * Each successful query updates last. To roll back a larger operation, stage
 * this context and publish last only after that operation succeeds. */
typedef struct {
    const MessiahCollisionScene *scenes;size_t count,selected,scene_budget;
    const MessiahSceneMoveConfig *config;
    MessiahCollisionWorkspace *scene_workspace,*object_workspace;
    MessiahCollisionMove last;
} MessiahCameraGroundWorld;
int messiah_world_camera_ground_ray(void *context,const float start[3],const float end[3],
    uint32_t *flags,float normal[3]);
/* Camera regular clearance through actual initial-pose all-scene collision.
 * kind0/1 from actual global5b1930,mode0,iterations1; budget applies per ray. Carries first
 * ray flags into second response. Output correction/flags atomic; scene scratch
 * expendable. Same dynamic-pose/cache limitations as world_move. */
int messiah_world_camera_clearance(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float desired[3],float clearance,uint8_t skip_zero,float corrected[3],uint32_t *flags);
/* Alternative camera sweep plus regular rays through real initial-pose world
 * collision. kind0/1,mode1,iterations1 required; per-query scene budget. Sphere
 * uses radius5/mode1, subsequent rays radius0/mode0. last_query supplies prior
 * sweep fraction/normal/response marker for zero-length sticky query behavior;
 * success replaces it with the LAST query (not combined statistics). Combined
 * flags are returned separately. All outputs and last_query preserved on error;
 * scratch may change. Inputs/outputs must not overlap. No dynamic pose/cache. */
int messiah_world_camera_obstacle_clearance(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    const float desired[3],const float reference[3],const float offset[3],const float current_target[3],
    float clearance,uint8_t skip_zero,MessiahCollisionMove *last_query,
    float corrected[3],float adjusted_target[3],uint32_t *flags);
typedef struct {
    MessiahCameraMotion motion;
    MessiahCameraState properties;
    float reference[3],desired_position[3],desired_target[3];
    float obstacle_offset[3],translation[3],property_speed;
    uint8_t translation_mode;
    MessiahCameraPositionLock position_lock;
    uint8_t position_lock_known,toggle_consumed;
} MessiahCameraUpdate;
typedef struct {
    MessiahCameraMotionControls motion;
    int32_t mode; /* original4f89d0 */
    uint8_t alternative_bypass,skip_zero_clearance; /* 7fddb4,5d2574 presence */
    /* NULL means disabled. Caller owns snapshots of7fddd8/7fddcc. */
    const float *primary_position,*secondary_position;
    uint8_t diagnostic; /* 715350: bypass position overrides */
    uint8_t debug_enabled,toggle_requested; /* 4fdb50,4fe1e6 */
} MessiahCameraUpdateControls;
/* Compose camera collision selection -> motion -> non-snap property smoothing
 * -> optional translation (camera1f0==1,1e0 vector). Inputs already reflect
 * source/target selection. Position overrides run before collision; known owned
 * position_lock supersedes secondary_position even when disabled. Post-motion
 * debug toggle captures before smoothing/translation; successful toggle sets
 * toggle_consumed, which tells the input owner to clear its request. Each
 * successful update resets toggle_consumed; failures preserve all state.
 * Requires known clearance and, when smoothing, current/desired properties.
 * Motion thresholds use LAST collision scale/fraction, not controls.motion's
 * threshold fields. kind0/1 and iterations1 required; config.mode ignored.
 * Atomic camera/last_query/flags/snap outputs; scratch expendable. No view,
 * projection, rendering, target-selection or frame scheduling implied. */
int messiah_world_camera_step(const MessiahCollisionScene *scenes,size_t count,
    size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace,
    MessiahCameraUpdate *camera,const MessiahCameraUpdateControls *controls,
    MessiahCollisionMove *last_query,uint32_t *flags,uint8_t *snapped);
#endif
