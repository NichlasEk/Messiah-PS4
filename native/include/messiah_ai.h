#ifndef MESSIAH_AI_H
#define MESSIAH_AI_H
#include <stddef.h>
#include <stdint.h>
/* Owned original-layout AI and initial group records. Runtime pointer slots
 * are zero, never serialized/host pointers. group is owned inline; the original
 * +0x17a pointer is represented by this member, not by bytes in record.
 * Initial constructor state only: no linked actors, target acquisition or tick. */
typedef struct {
    uint8_t record[444];
    uint8_t group[64];
    uint32_t valid;
} MessiahAIState;
/* Header >=542 bytes; caller supplies the serial allocated by its world.
 * Returns 0 for an AI-bearing actor (header type bits 0x18), 1 for no AI,
 * -1 invalid. Both nonzero results preserve output. No global counter effects. */
int messiah_ai_init(const void *header,size_t size,uint32_t serial,MessiahAIState *out);
/* Caller-owned world list, in original traversal order. SIZE_MAX ends links.
 * Every world-list entry must have valid AI, as in the original AI list.
 * References are indices, never raw pointers. */
typedef struct {
    const MessiahAIState *ai;
    uint32_t flags;
    uint8_t type;
    size_t attached_next,group_next;
} MessiahAIWorldActor;
typedef struct { int32_t health,strength,balance; } MessiahAIGroupStats;
/* Original 4b8530/4b8660 group calculations, including 4b8590 attachments.
 * leader's group+0 is the original divisor count; group+0x18 is distance.
 * budget bounds all visited actors, including repeated attachment visits.
 * 0 success; -1 invalid/divide fault/nonfinite; -2 exhausted budget.
 * Outputs and the supplied world remain unchanged on failure. No AI tick. */
int messiah_ai_group_statistics(const MessiahAIWorldActor *world,size_t count,
    size_t leader,size_t budget,MessiahAIGroupStats *out);
typedef struct {
    MessiahAIState state;
    size_t reset_target; /* SIZE_MAX or target whose AI+0x14 must be reset. */
} MessiahAIUpdate;
/* Original AIupdateAIvars over an explicit AI world snapshot. Targets are
 * indices (SIZE_MAX absent): actor target corresponds to AI+0x1c and group
 * target to group+8. positions supplies actor world positions. Scratch holds
 * count world descriptors and must not alias inputs/outputs. Budget bounds
 * each traversal stage. Returns 0, -1 invalid, -2 capacity/budget, atomically.
 * Caller commits state and target reset together; self-target reset is already
 * included in state before its counter increment. No target acquisition. */
int messiah_ai_update(const MessiahAIWorldActor *world,size_t count,size_t leader,
    int16_t health,int16_t header_health,size_t target,size_t group_target,
    const float (*positions)[3],MessiahAIWorldActor *scratch,size_t capacity,
    size_t budget,MessiahAIUpdate *out);
typedef struct { uint32_t key; int32_t deadline; } MessiahAITimer;
typedef struct { MessiahAITimer *entries; size_t count,capacity; } MessiahAITimers;
/* Owned equivalent of actor+0x220 list (44d8d0/44d910). First match wins;
 * missing lookup returns -1 as an ordinary deadline. New keys prepend.
 * Set returns -2 at capacity; malformed input returns -1. Failures preserve
 * state/output. Call keys retain all 32 bits (original operation+24).
 * due matches signed deadline < signed actor time, or a nonzero force byte. */
int messiah_ai_timer_get(const MessiahAITimers *timers,uint32_t key,int32_t *deadline);
int messiah_ai_timer_set(MessiahAITimers *timers,uint32_t key,int32_t deadline);
int messiah_ai_target_check_due(const MessiahAITimers *timers,uint32_t key,
    uint32_t actor_time,uint8_t force,int *due);
/* Type1 timer/control stage4512c0/451403/451440. Signed deadline>=time
 * clears core04000000 without invoking create. A due constructor's signed
 * result (including zero/negative) is added modulo32 to actor_time; nonzero
 * sets core04000000, zero preserves it. Callback status is separate from its
 * original constructor result. Capacity is checked before external effects.
 * Callback must not mutate this timer table/core flags; errors preserve them,
 * but callback-owned effects cannot be rolled back here. No matrix selection,
 * actor creation, attachment or scheduler is implemented by this wrapper. */
typedef int (*MessiahTimedActorCreate)(void *context,int32_t *constructor_result);
int messiah_actor_timed_create(MessiahAITimers *timers,uint32_t key,uint32_t actor_time,
    uint32_t *core_flags,MessiahTimedActorCreate create,void *context);
typedef struct { size_t actor; int32_t argument; uint32_t kind; } MessiahAIWork;
typedef struct { MessiahAIWork *entries; size_t count,capacity; } MessiahAIWorkQueue;
/* Original 4b7870 queue: one pending item per actor, regardless of kind.
 * A duplicate preserves the existing argument/kind. New items prepend.
 * Actor/kind are caller-owned tokens, never original pointers. */
int messiah_ai_work_push(MessiahAIWorkQueue *queue,const MessiahAIWork *work);
typedef int (*MessiahAIWorkRun)(void *context,const MessiahAIWork *work);
/* Original 4b7910 processes the oldest item, dropping it without executing
 * when its actor is absent from the live AI list. Returns 0 for one removal,
 * 1 for empty, -1 invalid/callback failure, -2 budget. Errors preserve queue.
 * Callback must not mutate this queue; external effects remain caller-owned.
 * A live item requires a callback even when its kind is not yet implemented. */
int messiah_ai_work_step(MessiahAIWorkQueue *queue,const size_t *live,size_t live_count,
    size_t budget,MessiahAIWorkRun run,void *context);
typedef struct {
    uint32_t random_state;
    int32_t deadline;
    uint8_t due,immediate;
} MessiahAITargetSchedule;
/* Prepare original 4b79b0 scheduling decision without side effects. A due
 * check consumes one original CRT random step (separate from animation RNG).
 * Caller must commit timer/random state and queue/execute the requested search;
 * a prepared result alone does not perform a search. A skipped check preserves
 * random state and reports the existing deadline, immediate=0. */
int messiah_ai_target_schedule_prepare(const MessiahAITimers *timers,uint32_t key,
    uint32_t actor_time,int32_t interval,uint8_t force,uint32_t random_state,
    MessiahAITargetSchedule *out);
/* Original4b79b0 scheduling plus dispatch. kind is the caller's target-search
 * work token; queued work stores interval as its argument. Due unforced checks
 * enqueue/deduplicate; forced checks require a successful immediate run service.
 * Timer/queue capacity is checked before any effects; failures preserve timers,
 * queue, random and out. run must preserve its own state on failure and must
 * neither read nor mutate timers/queue/random/out (original search does not).
 * Inputs/outputs must be disjoint. Queue may be NULL for skipped/forced checks.
 * 0 handled (inspect out.due/immediate), -1 invalid/service failure, -2 capacity.
 * Queuing is not execution; host must process work with actual target search. */
int messiah_ai_target_schedule_dispatch(MessiahAITimers *timers,MessiahAIWorkQueue *queue,
    uint32_t *random_state,size_t actor,uint32_t kind,uint32_t key,uint32_t actor_time,
    int32_t interval,uint8_t force,MessiahAIWorkRun run,void *context,
    MessiahAITargetSchedule *out);
typedef struct {
    float position[3],offset[3]; /* original18 and54 */
    uint32_t actor_flags,header_class;
    uint8_t type,rank;
} MessiahNearbyActor;
typedef struct {
    uint32_t header_class,type,rank; /* shared5d257c/80/84 */
    size_t selected; /* original observer23c as index; SIZE_MAX absent */
} MessiahNearbyState;
/* Original44c4b0, ordered first qualifying actor (including observer), NOT nearest.
 * Enabled0 clears shared fields; otherwise miss retains them. set_target clears
 * selected first, and stores a hit only when nonzero. Eligibility actor_flags100;
 * strict radius squared against candidate.position-observer+candidate.offset.
 * Finite used inputs, explicit budget. 0 success,-1 invalid,-2 budget; atomic. */
int messiah_actor_nearby(const MessiahNearbyActor *actors,size_t count,
    const float observer[3],int32_t enabled,float radius,uint8_t set_target,
    size_t budget,MessiahNearbyState *state);
/* Original4478f0: horizontal observer-minus-target, normalized against
 * (rotation[2],-rotation[8]) from actor+0x78. Bone argument is unused in
 * the original. Returns original signed angle units (4096 per revolution),
 * including its degenerate zero-vector behavior. -1 invalid/float overflow;
 * output unchanged on failure. Rotation needs only these two finite entries. */
int messiah_ai_sight_angle(const float observer[3],const float target[3],
    const float rotation[12],int32_t *out);
/* Snapshot for original 4b7ab0 perception. AI and object traversal orders are
 * separate index arrays; objects may have no AI. No original pointer bytes. */
typedef struct {
    const MessiahAIState *ai;
    float position[3], sight_point[3]; /* selected bone translation, if present */
    uint32_t flags,state;
    size_t scene;
    uint16_t body_radius,object_range;
    uint8_t category,sight_bone,has_sight_point,has_action,action_noise;
} MessiahAISearchActor;
typedef struct { size_t actor; uint8_t kind; } MessiahAIContact;
typedef struct {
    MessiahAIContact contacts[20];
    size_t count;
    uint32_t elapsed;
    uint8_t flags,previous_flags;
} MessiahAISearchResult;
/* Services return 0 on success. angle supplies original 4478f0 signed angle;
 * ai_blocked supplies 4b8e60's nonzero result; object_blocked supplies the
 * 42b0d0 ray hit flag. scene=SIZE_MAX requests global scene traversal.
 * query_kind carries original global5b1930 explicitly: search starts at1;
 * after any AI visibility call, later object rays use0. AI visibility rays
 * themselves always use1. This affects material filtering.
 * Services must be read-only: no world, queue or script state mutations. */
typedef struct {
    void *context;
    int (*angle)(void *,size_t observer,size_t candidate,uint8_t bone,int32_t *angle);
    int (*ai_blocked)(void *,size_t observer,size_t candidate,int *blocked);
    int (*object_blocked)(void *,size_t scene,int32_t query_kind,const float start[3],
        const float end[3],int *blocked);
} MessiahAISearchServices;
/* Original4b8e60 endpoint selection and ray result. has_sight_point represents
 * presence of the model bone-matrix array. Only when BOTH arrays exist may
 * a nonzero sight_bone use its translation; otherwise BOTH use position.
 * A zero sight_bone uses position even with a matrix array. Requires the
 * object_blocked ray service (radius0, iterations1, remaining mode flags0).
 * Returns0 success, -1 invalid/missing/failed service; output failureatomic.
 * Ray nonzero hit flags are normalized to blocked=1. No global mode mutation. */
int messiah_ai_visibility(const MessiahAISearchActor *observer,
    const MessiahAISearchActor *target,const MessiahAISearchServices *services,
    int *blocked);
/* Parent/target use SIZE_MAX for absent. The ordered lists must not contain
 * duplicate indices. AI list entries require valid AI. Scratch and seen each
 * hold count bytes and must not alias each other, inputs or result. Scratch is
 * expendable; result/seen commit only on success. seen contains resulting
 * AI+18f bytes (0 for actors without AI), including unchanged skipped actors.
 * Caller commits result fields and seen atomically; contact indices stay owned
 * references, never bytes in AI pointer slots. Does not assign current target.
 * 0 success; -1 invalid/missing/failed service; -2 traversal budget exhausted. */
int messiah_ai_search(const MessiahAISearchActor *world,size_t count,
    const size_t *ai_order,size_t ai_count,const size_t *object_order,size_t object_count,
    size_t observer,size_t parent,size_t target,int32_t interval,size_t budget,
    const MessiahAISearchServices *services,uint8_t *scratch,uint8_t *seen,
    MessiahAISearchResult *out);
typedef struct { float position[3];uint8_t type; } MessiahAIAimCandidate;
typedef struct { float position[3],angle; } MessiahAIAim;
/* Original44cc60: target bypasses type mask and copies AI+38 angle;
 * otherwise last matching contact wins. Empty/no-AI clears angle only.
 * NULL contact slots are skipped. Caller supplies known ordered contacts.
 * Budget bounds contacts; finite geometry required only for matching entries.
 * Output preserved on failure. Unused Call9 second operand is handled by VM. */
int messiah_ai_aim(uint8_t has_ai,const float position[3],const float matrix[12],
    const MessiahAIAimCandidate *target,float target_angle,
    const MessiahAIAimCandidate *const *contacts,size_t count,int32_t mask,
    size_t budget,MessiahAIAim *state);
/* Query95 ignores mask and converts original254 using x86 masked shifts. */
int messiah_ai_aim_query(const MessiahAIAim *state,int32_t *value);
#endif
