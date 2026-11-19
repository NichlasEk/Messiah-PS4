#ifndef MESSIAH_SCN_H
#define MESSIAH_SCN_H
#include <stddef.h>
#include <stdint.h>
/* Borrowed immutable SCN bytes; original writes runtime pointers into this file
 * buffer. Native code never does so. Data must outlive the view. */
typedef struct { const uint8_t *data;size_t size;uint16_t count; } MessiahScn;
typedef struct {
    uint16_t id,owner_flags;
    char filename[16];
    uint8_t initial_spawn,initial_load,enabled,serialized_loaded;
    uint8_t opaque[4]; /* +24..27, not yet interpreted */
    uint32_t serialized_model,serialized_next; /* opaque disk words, never pointers */
} MessiahScnEntry;
/* Validates marker127, exact 8+count*36 size, and nonempty terminated filenames.
 * No sequential-ID assumption: record+2 is owner_flags, NOT upper index bits.
 * 0 success, -1 invalid; view unchanged on failure. */
int messiah_scn_open(const void *data,size_t size,MessiahScn *out);
/* First record flagged for initial spawning, in serialized order.
 * Returns 1 when absent. The zero-based output changes only on success. */
int messiah_scn_spawn_index(const MessiahScn *view,size_t *out);
int messiah_scn_entry(const MessiahScn *view,size_t index,MessiahScnEntry *out);
/* Initial owned state before resource loading. Original481022 clearsloaded,
 * writes byte25=255; optional selected scene overrides spawn/load bytes.
 * selected=SIZE_MAX retains disk defaults, otherwise must be in range.
 * Runtime model/next pointers are excluded; next is an index or SIZE_MAX.
 * Outputs unchanged on failure. This does not load or enable a scene. */
typedef struct {
    MessiahScnEntry entry;
    size_t next;
    uint8_t loaded;
} MessiahScnInitial;
int messiah_scn_initial(const MessiahScn *view,size_t index,size_t selected,
    MessiahScnInitial *out);
/* Owned scene order, equivalent to original715320. head/next are indices;
 * SIZE_MAX ends a list. Token index+1 uniquely identifies each entry, independent
 * of serialized IDs. Entries may include unloaded/disabled scenes. */
typedef struct {
    const MessiahScnInitial *entries;
    size_t count,head,budget;
} MessiahScnRegistry;
/* InitActor.scene_lookup-compatible service. Original47de40/47dde0 compares
 * case-sensitive nonempty basenames, ignoring suffix from the first dot.
 * First match in linked order wins, including unloaded/disabled entries.
 * name is a bounded span without NUL. 0 success (token0 means missing),
 * -1 malformed/reference, -2 traversal budget. Output unchanged on error. */
int messiah_scn_lookup(void *registry,const uint8_t *name,size_t length,uint32_t *token);
/* Original47de80 load controller. Services own resource work and must stage
 * their effects until success. advance corresponds to41f5b0 and returns the
 * original signed work/time result plus whether reading completed. finish
 * corresponds to47d080, restore to47e860. Neither may be omitted when ready.
 * finish sees loaded=enabled=0; restore sees loaded=1,enabled=0 and may apply
 * persisted scene state. Returning nonzero fails without changing state/used.
 * This controller does not implement the model's 20 streaming stages itself. */
typedef struct {
    void *context;
    int (*advance)(void *,const MessiahScnInitial *,int32_t budget,int32_t *used,int *ready);
    int (*finish)(void *,const MessiahScnInitial *);
    int (*restore)(void *,MessiahScnInitial *);
} MessiahScnLoadServices;
int messiah_scn_load(MessiahScnInitial *state,int32_t budget,
    const MessiahScnLoadServices *services,int32_t *used);
/* Original500484/500684, populated by41cef0 and cleared by41ce30.
 * Object tokens are nonzero and local to their scene; zero means a free slot. */
typedef struct { uint32_t object[128],scene[128]; } MessiahSceneObjectRegistry;
typedef struct { uint32_t token,flags;uint8_t state; } MessiahSceneObjectRegistration;
/* Objects supplied in actual runtime linked-list order. Flags&0x1d44 qualify.
 * First free slot wins; full table silently skips objects as original does.
 * Successful insert clears object state(d7); skipped objects remain unchanged.
 * Repeated registration can insert duplicates, matching original. Budget charges
 * each object and each searched slot. All public outputs unchanged on failure;
 * registry/objects/added disjoint. This does not activate or load the scene. */
int messiah_scn_objects_register(MessiahSceneObjectRegistry *registry,uint32_t scene,
    MessiahSceneObjectRegistration *objects,size_t count,size_t budget,size_t *added);
int messiah_scn_objects_remove(MessiahSceneObjectRegistry *registry,uint32_t scene);
/* Original4b7134..4b7195 action gate, after scene/pointer checks.
 * category is actual actor25c+2, or -1 when unknown. Returns1 eligible,0
 * rejected,-1 invalid category,-4 missing category when that flag needs it. */
int messiah_scn_object_eligible(uint32_t flags,int32_t category);
typedef struct {
    uint32_t scene;uint8_t enabled,loaded;
    const MessiahSceneObjectRegistration *objects;size_t count;
    const float (*positions)[3]; /* Current object10 positions, same order as objects. */
} MessiahSceneObjectSnapshot;
/* Collect registry SLOT indices in original0..127 order after scene and flag
 * gates. Uses current snapshots, not registration-time flags. Missing referenced
 * scene/object returns-4, duplicate matching identities -1. Disabled/unloaded
 * scenes are skipped before object lookup. Each slot/lookup consumes budget.
 * Output slots/count atomic; arrays disjoint. Does not perform angular/range
 * selection, visibility, attachment or effects. */
int messiah_scn_object_candidates(const MessiahSceneObjectRegistry *registry,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,int32_t category,
    size_t budget,uint8_t *slots,size_t capacity,size_t *count);
typedef struct {
    double angle_limit,distance_squared_limit;
    size_t selected; /* Registry slot, SIZE_MAX if none. */
} MessiahSceneObjectAim;
/* Original4b7560..4b765a score/ranking after eligibility. Nonnegative mode
 * uses XYZ, negative mode XZ. Facing is supplied as original stack10 vector,
 * NOT normalized here. Delta rounds to float before length/angle calculation.
 * Score equal to the stored angle bound replaces earlier slot; distance must be STRICTLY below bound,
 * which does not shrink on selection. Coincident points take the original clamped 180-degree construction.
 * Returns1 selected,0 rejected,-1 invalid; aim unchanged on error/rejection.
 * Explicit finite data policy; no attachment or interaction effects. */
int messiah_scn_object_rank(const float position[3],const float origin[3],
    const float facing[3],int32_t mode,size_t slot,MessiahSceneObjectAim *aim);
/* Compose live gates and ranking. Separate budgets for gate lookup and rank
 * lookup; output aim atomic across all candidates. Missing positions return-4.
 * Registry order is retained; no effects, visibility or caller threshold defaults. */
int messiah_scn_object_select(const MessiahSceneObjectRegistry *registry,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,int32_t category,
    const float origin[3],const float facing[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim);
/* Selected-object frame from4b72e3..4b743b. Preserves matrix translation.
 * Finite noncoincident inputs required; undefined zero-length original fails
 * atomically. Cross products are intentionally NOT normalized. */
int messiah_scn_object_frame(const float position[3],const float reference[3],
    float matrix[12]);
#endif
