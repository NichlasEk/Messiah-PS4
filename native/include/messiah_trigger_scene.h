#ifndef MESSIAH_TRIGGER_SCENE_H
#define MESSIAH_TRIGGER_SCENE_H
#include "messiah_3dx.h"
#include "messiah_object_queue.h"
/* Owned mutable state for one loaded3DX set. Original data and mesh descriptors
 * remain borrowed through source and must outlive this scene. Arrays are stable
 * until destroy; do not replace pointers or change counts/topology externally.
 * Nodes own current trigger flags/state; contact fields are initial geometry
 * snapshots and must use current node flags/state when evaluating an actor. */
typedef struct {
    Messiah3dx source;
    size_t count,mesh_count,camera_count,allocated_bytes;
    MessiahTriggerNode *nodes;
    MessiahTriggerContact *contacts;
    Messiah3dxTrigger *records;
    MessiahTriggerAnimationLink *links;
    MessiahTriggerAnimation *animations;
    Messiah3dxObjectAnimation *resources;
    uint8_t *animation_present;
    struct MessiahObjectClock {uint32_t phase;uint8_t flags,known;} *clocks;
    uint8_t process_keyframes,process_scroll_uv;
    MessiahTriggerCameraPoint *cameras;
} MessiahTriggerScene;
/* Requires an opened valid3DX view. Bounded allocations; per_item_budget bounds each existing loader invocation.
 * Failure preserves *out. Allocation/capacity failure -2, invalid data -1.
 * Successful output must be destroyed before replacement by caller. */
int messiah_trigger_scene_create(const Messiah3dx *view,size_t per_item_budget,
    size_t byte_limit,MessiahTriggerScene **out);
int messiah_trigger_scene_segment(MessiahTriggerScene *,size_t trigger,uint8_t first,uint8_t last);
int messiah_object_pose(const uint8_t left[44],const uint8_t right[44],
    float fraction,const float parent[12],float out[12]);
void messiah_trigger_scene_tick_clocks(MessiahTriggerScene *);
void messiah_trigger_scene_destroy(MessiahTriggerScene *scene);
/* Original linked activation using owned node->mesh->animation bindings. */
int messiah_trigger_scene_activate(MessiahTriggerScene *scene,size_t head,
    uint16_t frame,uint8_t mode,uint8_t state,size_t budget);
typedef struct { size_t visited,hits,stopped_index; } MessiahTriggerSceneReport;
/* Compose4400b0 with owned contact/camera state. Camera selection in pass must
 * belong to this scene (cross-scene selection ownership is caller work).
 * Caller supplies real actor geometry/header flags and known camera controls.
 * Reads animation state live; supports non-spawning flag1 direct/chained
 * activation. Flag4 matching activation requires object bindings below;
 * flag1+2000 remains unsupported.
 * budget bounds each traversal independently.
 * Unsupported reached effects return-3. Earlier visited effects remain committed;
 * failing trigger retains the outer pass's state-bit clear. Report is diagnostic.
 * Does not run object playback or advance time. */
int messiah_trigger_scene_check(MessiahTriggerScene *scene,MessiahTriggerActor *actor,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float camera_target[3],
    size_t budget,MessiahTriggerSceneReport *report);
/* World supplies actual original actor234 owner and globally unique mesh handles.
 * Shared queue and handles must outlive the call. No invented object identities.
 * Missing bindings fail only when a use trigger reaches queue insertion.
 * Successful queue insertion can remain if subsequent chain validation fails;
 * native failure staging is not original partial-write emulation. */
typedef struct {
    MessiahObjectQueue *queue;
    uint64_t owner;
    const uint64_t *objects;
    size_t count;
} MessiahTriggerObjectBindings;
int messiah_trigger_scene_check_objects(MessiahTriggerScene *scene,MessiahTriggerActor *actor,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float camera_target[3],
    size_t budget,MessiahTriggerSceneReport *report,const MessiahTriggerObjectBindings *objects);
#endif
