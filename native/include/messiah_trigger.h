#ifndef MESSIAH_TRIGGER_H
#define MESSIAH_TRIGGER_H
#include <stdint.h>
#include <stddef.h>
/* Script call 133 checks inclusive bounds around the selected trigger. */
int messiah_trigger_box_contains(const float position[3],const float center[3],const float extent[3]);
/* Original43f956..43f9c4 spherical gate (non-plane triggers).
 * Actor position18 + body offset1a0, unsigned radius19c;
 * trigger position0c and radius24. Strict squared-distance comparison with
 * x87 ordering and double spills. Negative trigger radius is not clamped.
 * check_distance=0 bypasses the comparison, as in the original helper.
 * Finite coordinates required; radius may be nonfinite as in original data.
 * NaN squared radius fails the comparison; bypass still accepts it.
 * Invalid input preserves output. No trigger effects. */
int messiah_trigger_sphere_test(const float actor_position[3],const float body_offset[3],
    uint16_t body_radius,const float trigger_position[3],float trigger_radius,
    uint8_t check_distance,uint8_t *inside);
/* Original43f74c..43f891 plane gate: current point on/behind plane0,
 * previous point strictly in front, current point strictly behind planes1..4.
 * planes are five equations (x,y,z,d), originally mesh3c..88.
 * Finite inputs required. Geometry only; output preserved on invalid input. */
int messiah_trigger_plane_test(const float position[3],const float previous[3],
    const float planes[5][4],uint8_t *crossed);
typedef struct {
    size_t next; /* SIZE_MAX ends the original trigger40 chain. */
    uint16_t state,flags; /*28/2a*/
    int16_t saved_distance; /*30*/
    uint16_t saved_height; /*32*/
} MessiahTriggerNode;
typedef struct {
    uint32_t actor_flags; /*188*/
    uint16_t header_flags; /*180*/
    size_t camera_trigger; /* shared5d2574, SIZE_MAX absent */
    float camera_distance,camera_height; /* camera1b0/1a8 */
} MessiahTriggerPass;
typedef int (*MessiahTriggerVisit)(void *context,size_t index,uint8_t *hit);
/* Original4400b0 outer pass. scene_count is original header14, not node capacity.
 * Preflights chain/camera index and budget before mutations. Callback performs
 * real43f720 effects; it may update fields but must not change topology/storage.
 * Callback failure leaves prior effects committed, like script execution.
 * No callback is required for an empty/entirely skipped chain. */
int messiah_trigger_pass(uint16_t scene_count,MessiahTriggerNode *nodes,size_t count,
    size_t head,MessiahTriggerPass *state,MessiahTriggerVisit visit,void *context,size_t budget);
typedef struct {
    float position[3],previous[3],body_offset[3],facing[3],normal[3];
    uint32_t core_flags,actor_flags;
    uint16_t body_radius;
    uint8_t is_player;
} MessiahTriggerActor;
typedef struct {
    float position[3],direction[3],radius,planes[5][4];
    uint16_t flags,state;
    uint8_t has_planes,linked_animation_active,has_message;
} MessiahTriggerContact;
/*43f720 plane/ordinary/directional contact branches. Returns0 with hit, -1 on
 * invalid inputs, -3 when a reached interaction/camera/message effect needs a
 * service not implemented here. All failures preserve actor/trigger/hit.
 * hit is the original return, which may be1 even when facing prevents marking.
 * Does not clear trigger state before entry (outer pass owns that step). */
int messiah_trigger_contact(MessiahTriggerActor *actor,MessiahTriggerContact *trigger,
    uint8_t check_distance,uint8_t *hit);
typedef struct {
    uint32_t override_active; /*7fdd80*/
    uint8_t transition_active,locked; /*7fdd84/7fdda4*/
    uint16_t scene_camera_count; /*scene1a*/
} MessiahTriggerCameraControls;
/* Camera branch43fd81 after spherical geometry passes and flags1/4/8/10 are
 * absent. Saves/restores use the same nodes and pass as messiah_trigger_pass.
 * Returns-3 for reached scene nearest-point selection, -1 invalid storage.
 * Failure preserves state. Does not perform geometry or message dispatch. */
int messiah_trigger_camera_enter(MessiahTriggerNode *nodes,size_t count,size_t index,
    MessiahTriggerPass *state,const MessiahTriggerCameraControls *controls,
    int16_t distance,int16_t height);
typedef struct { float position[3];size_t next; } MessiahTriggerCameraPoint;
/*43f120: nearest point with squared distance strictly below100000000;
 * ties retain the first point. Always sets controls.locked even when no point
 * qualifies, preserving target then. Finite inputs and bounded acyclic list.
 * Failure preserves controls and target. No interpolation or view transform. */
int messiah_trigger_camera_nearest(const MessiahTriggerCameraPoint *points,size_t count,
    size_t head,const float actor_position[3],MessiahTriggerCameraControls *controls,
    float target[3],size_t budget);
/* Object e4 animation fields written by original43f1c0. */
typedef struct { uint8_t state,mode;uint16_t frame; } MessiahTriggerAnimation;
typedef struct { size_t animation;uint8_t has_mesh; } MessiahTriggerAnimationLink;
/* Start at supplied head (caller passes current trigger.next). Process only
 * consecutive flag2 nodes; first non-flag2 terminates, not skips. SIZE_MAX
 * animation denotes a mesh with no animation. Shared animation indices allowed.
 * Missing mesh, bad links/cycles or budget failure preserve all animations. */
int messiah_trigger_activate_chain(const MessiahTriggerNode *nodes,
    const MessiahTriggerAnimationLink *links,size_t count,size_t head,
    MessiahTriggerAnimation *animations,size_t animation_count,uint16_t frame,
    uint8_t mode,uint8_t state,size_t budget);
#endif
