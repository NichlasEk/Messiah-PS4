#ifndef MESSIAH_TRIGGER_SCENE_H
#define MESSIAH_TRIGGER_SCENE_H
#include "messiah_3dx.h"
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
    MessiahTriggerCameraPoint *cameras;
} MessiahTriggerScene;
/* Requires an opened valid3DX view. Bounded allocations; per_item_budget bounds each existing loader invocation.
 * Failure preserves *out. Allocation/capacity failure -2, invalid data -1.
 * Successful output must be destroyed before replacement by caller. */
int messiah_trigger_scene_create(const Messiah3dx *view,size_t per_item_budget,
    size_t byte_limit,MessiahTriggerScene **out);
void messiah_trigger_scene_destroy(MessiahTriggerScene *scene);
/* Original linked activation using owned node->mesh->animation bindings. */
int messiah_trigger_scene_activate(MessiahTriggerScene *scene,size_t head,
    uint16_t frame,uint8_t mode,uint8_t state,size_t budget);
#endif
