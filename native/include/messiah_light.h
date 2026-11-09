#ifndef MESSIAH_LIGHT_H
#define MESSIAH_LIGHT_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t owner;
    float position[3],radius;
} MessiahLightBounds;
/* Selection predicate/order from4ce2d0. Input follows original linked-list
 * order; owner0 on either side matches any owner. Strict sphere overlap,
 * original extended arithmetic. Radius sign is retained as in original.
 * Selected indices refer to caller's array. This does not prepare projection
 * or spotlight data (original421060/4cdf90), nor accumulate contributions.
 * 0 success,-1 invalid input,-2 budget/capacity exhausted. Outputs unchanged
 * on failure. Input and output storage must be disjoint. */
int messiah_light_select(const MessiahLightBounds *lights,size_t count,
    uint32_t owner,const float position[3],float radius,size_t budget,
    size_t *indices,size_t capacity,size_t *selected);
typedef struct {
    float position[3],screen[2],scale;
} MessiahLightProjection;
/* Original421060 including467080 point transform. projection is camera+a8;
 * matrix is camera+b0. If transformed Z is zero, preserve previous screen
 * and scale. X uses extended scale, Y uses its stored float. 0 success,
 * -1 invalid/nonrepresentable result; output unchanged on failure. */
int messiah_light_project(const float position[3],const float matrix[12],
    float projection,MessiahLightProjection *out);
typedef struct {
    uint32_t flags;
    float color[3];
    MessiahLightProjection projected;
    float radius,radius_squared,inverse_squared;
    float planes[2][4],extent;
} MessiahPreparedLight;
/* Original4cdf90 with467020 direction transform. Uses projected.position and
 * extent, writes both spotlight planes; no direction normalization. Other
 * fields unchanged. 0 success,-1 invalid/nonrepresentable; failure atomic. */
int messiah_light_spotlight(const float direction[3],const float matrix[12],
    MessiahPreparedLight *light);
/* Original4ce500: ordered, already selected/prepared lights. Bit1 uses screen
 * distance, otherwise bit8 point or bit16 spotlight. Bit2 selects accumulator1.
 * Count0 preserves accumulators; nonzero clears them before accumulation.
 * No final channel clamp. Preparation of spotlight planes is a separate step.
 * 0 success,-1 invalid arithmetic/input,-2 budget exhausted; output atomic. */
int messiah_light_accumulate(const MessiahPreparedLight *lights,size_t count,
    const MessiahLightProjection *point,size_t budget,float out[2][3]);
typedef struct {
    uint32_t owner;
    float position[3],direction[3];
    MessiahPreparedLight prepared;
} MessiahLight;
typedef struct {
    MessiahPreparedLight *prepared;
    size_t *indices,capacity;
    MessiahLightProjection point;
} MessiahLightWorkspace;
/* Full4ce3c0 calculation, with ordered registry and explicit camera/workspace.
 * Commits selected projection/spotlight caches and query projection on success.
 * Caller initializes workspace.point: original zero-Z projection retains old
 * scratch fields, so no implicit substitute is made for those fields here.
 * Prepared/indices scratch may change on failure; lights, point and out do not.
 * Storage must be disjoint. 0 success,-1 invalid,-2 budget/capacity exhausted.
 * Caller still supplies live light records; this does not load/register them. */
int messiah_light_evaluate(MessiahLight *lights,size_t count,uint32_t owner,
    const float position[3],float radius,const float matrix[12],float projection,
    size_t budget,MessiahLightWorkspace *workspace,float out[3]);
typedef struct {
    MessiahLight *lights;
    size_t count;
    const float *matrix;
    float projection;
    size_t budget;
    MessiahLightWorkspace *workspace;
} MessiahLightRefreshContext;
/* Direct Messiah3dxLightRefresh adapter. Original grid lighting queries owner0.
 * Successful evaluation commits light caches (external service effects under
 * the grid API contract); stage context records if an enclosing transaction
 * needs to roll those back. */
int messiah_light_refresh(void *context,const float position[3],float radius,
    float contribution[3]);
typedef struct {
    MessiahLight light;
    float base_position[3],base_color[4],base_radius,factor,phase,rotation[12];
    uint32_t remaining,total;
} MessiahLightRuntime;
/* Original4cdd70 state construction from one resolved103-byte template.
 * Direction may be NULL (zero vector). owner is a native token; template+5d
 * clears it. Colors start zero until update. No allocation/list insertion.
 * 0 success,-1 invalid/nonrepresentable; output unchanged on failure. */
int messiah_light_init(const uint8_t *record,size_t size,uint32_t owner,
    const float position[3],const float color[4],const float direction[3],
    float radius,MessiahLightRuntime *out);
/* One4ce870 update, with explicit owner eligibility and shared4408d0 RNG.
 * Template is the original103-byte record; rotation is prepared by constructor.
 * Ineligible lights still decrement remaining; zero means persistent. expired
 * signals removal when decrement reaches0. No registry mutation/counters here.
 * 0 success,-1 invalid/unsafe; runtime,RNG,expired unchanged on failure. */
int messiah_light_update(MessiahLightRuntime *runtime,const uint8_t *record,
    size_t size,int eligible,uint32_t random[3],int *expired);
typedef struct { MessiahLightRuntime runtime;size_t template_index;uint32_t id; } MessiahLightEntry;
typedef struct {
    MessiahLightEntry *entries;
    size_t count,capacity;
    uint32_t random[3];
} MessiahLightRegistry;
typedef struct { uint32_t owner;uint8_t enabled,loaded; } MessiahLightOwner;
typedef struct { size_t visited,eligible,removed; } MessiahLightTick;
/* Prepend constructed entry, preserving stable nonzero caller-issued ID.
 * Templates are a validated CMP light span; table size must be multiple103.
 * 0 success,-1 invalid,-2 capacity/budget; registry unchanged on failure. */
int messiah_light_insert(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,size_t index,uint32_t id,uint32_t owner,const float position[3],
    const float color[4],const float direction[3],float radius,size_t budget);
/* Ordered4ce870 traversal: owner0 eligible; otherwise require matching unique
 * owner and both flags. Expired entries removed stably after update. Counters
 * include entries before removal. Shared RNG follows traversal order.
 * Caller scratch holds count entries, must be disjoint; may change on failure.
 * Budget bounds visits and validation/owner comparisons. Registry/RNG/stats
 * commit together on success. -1 invalid/missing owner, -2 budget/capacity. */
int messiah_light_tick(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,const MessiahLightOwner *owners,size_t owner_count,
    MessiahLightEntry *scratch,size_t capacity,size_t budget,MessiahLightTick *stats);
/* Evaluate current registry in order using caller-owned packed-light scratch.
 * Successful preparation caches copied back; runtime/IDs/RNG unchanged.
 * No owner-eligibility filtering here, matching original4ce2d0. Scratch may
 * change on failure, registry/workspace.point/output do not. Disjoint storage
 * required. 0 success,-1 invalid,-2 budget/capacity exhausted. */
int messiah_light_registry_evaluate(MessiahLightRegistry *registry,uint32_t owner,
    const float position[3],float radius,const float matrix[12],float projection,
    size_t budget,MessiahLight *scratch,size_t capacity,
    MessiahLightWorkspace *workspace,float out[3]);
typedef struct {
    MessiahLightRegistry *registry;
    const float *matrix;
    float projection;
    size_t budget;
    MessiahLight *scratch;
    size_t capacity;
    MessiahLightWorkspace *workspace;
} MessiahLightRegistryRefreshContext;
/* Grid callback adapter for registry evaluation, owner0 as original. Cache
 * commits remain external service effects under the grid-light API contract. */
int messiah_light_registry_refresh(void *context,const float position[3],
    float radius,float contribution[3]);
/* Type30 post-resolution placement/gating (4605df..46080f). selector<0 uses
 * vector_position, ==0 actor_position, >0 bone matrix translation (12 floats
 * per bone). Missing bone array skips creation; invalid bone index errors.
 * Templatebyte102 suppresses creation when gate (original5bce18) is nonzero.
 * 0 created,1 skipped,-1 invalid,-2 registry capacity/budget. Skips/errors
 * preserve registry. Operand resolution and actor scene lookup are upstream. */
int messiah_light_spawn(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,size_t index,uint32_t id,uint32_t owner,float selector,float gate,
    const float actor_position[3],const float vector_position[3],
    const float *bones,size_t bone_count,const float color[4],const float direction[3],
    float radius,size_t budget);
#endif
