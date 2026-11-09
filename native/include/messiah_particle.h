#ifndef MESSIAH_PARTICLE_H
#define MESSIAH_PARTICLE_H
#include "messiah_action_animation.h"
#include "messiah_pik.h"
#include "messiah_cmp.h"
/* Original43af10 entry filters, BEFORE image/script resource lookup. Values
 * are explicit runtime globals4f7124 and5bce18, whose wider meaning remains
 * unassigned. Returns0 continue,1 silent reject,2 counted reject,-1 invalid.
 * No mutation/allocation/RNG. Caller increments reject counter only for2.
 * Original unordered floating comparisons (NaN) are preserved. */
int messiah_particle_entry_gate(const uint8_t *record,size_t size,uint8_t mode,
    float value4f7124,float value5bce18);
/* AFTER resource binding and owner/fallback scene selection. 2 counted reject
 * if no selected scene or disabled/unloaded;0 proceed without visibility when
 * mode!=0;3 requires actual visibility service before allocation. No inferred
 * visibility result or fallback scene lookup is performed here. */
int messiah_particle_scene_gate(uint8_t present,uint8_t enabled,uint8_t loaded,uint8_t mode);
/* Explicit opaque32-bit bindings for original record slots. These are tokens,
 * never native pointers and never dereferenced by numeric/identity stages.
 * scene is already selected from owner scene or fallback lookup. */
typedef struct {
    uint32_t scene,owner,transform,previous,script_variables;
    int32_t override_value;
    uint16_t group;
    uint8_t mode;
} MessiahParticleIdentity;
/* Original43b136..43b242 field writes AFTER copying resource/script-bound
 * template. Caller owns list publication and script-variable allocation.
 * Disabled override clears180/184; enabled keeps template184 program token
 * and substitutes per-instance variables token180. No allocation/RNG.
 * Inputs disjoint;0 success,-1 invalid, output unchanged on failure. */
int messiah_particle_init_identity(uint8_t *record,size_t size,
    const MessiahParticleIdentity *identity);
typedef struct {
    uint32_t variables,program; /* Opaque source-resource tokens. */
    uint16_t count;
} MessiahParticleScriptBinding;
/* Original43b0c5..43b136 mutable TEMPLATE script binding. Matching ID with
 * nonzero program preserves cached fields; otherwise installs resolved source.
 * override -1 clears only152/184, preserving180/17c as original. Supply source
 * only after actual descriptor resolution. 0 success,-2 source required,
 * -1 invalid. Failure leaves template unchanged. No dereferences/allocation. */
int messiah_particle_template_script(uint8_t *record,size_t size,int32_t override_value,
    const MessiahParticleScriptBinding *source);
typedef struct {
    uint32_t header,image; /* Opaque resolved resource tokens; header0=missing. */
    uint16_t flags,radius;
} MessiahParticleImageBinding;
/* Original43af8e..43b068 image branch on mutable template. cached_image is the
 * current image in the already-bound header (not the template's image slot).
 * resolved is required only on lookup; header0 reports missing. 0 success,
 * 1 original resource rejection (prefix/header writes retained),-2 non-image or
 * unsupported cold zero-ID branch,-3 resolution required,-1 invalid cache/input.
 * Negative returns preserve template; positive rejection intentionally mutates.
 * No loader, atlas, dereferences or owned reference changes. */
int messiah_particle_template_image(uint8_t *record,size_t size,uint32_t cached_image,
    const MessiahParticleImageBinding *resolved);
/* Original43b9e8..43baa3 final numeric initialization stage on a516-byte
 * particle record. Legacy pointer slots are opaque and never dereferenced.
 * Caller passes resolved image frame count; required only for random frame
 * mode (record148!=0 &&149==0). Shared animation RNG is consumed1 or2 times.
 * Earlier constructor stages, resource ownership and list publication are
 * separate. 0 success,-1 invalid; on failure both record and RNG unchanged.
 * Buffers/state must be disjoint; record is exactly516bytes. */
int messiah_particle_init_tail(uint8_t *record,size_t size,
    uint32_t image_frames,MessiahAnimationRandom *random);
/* Original43b8ed..43b9e8: optional randomized sizes, signed lifetime
 * derivatives and directional position offset. Consumes two shared draws only
 * when1dd is nonzero. Preserves original zero-lifetime IEEE behavior; no clamp.
 * Same record/disjoint/error contract as init_tail; does not run init_tail. */
int messiah_particle_init_size(uint8_t *record,size_t size,MessiahAnimationRandom *random);
/* Original439db0: position54 and direction78 spread from amplitudes84..98
 * and mode bytesb4..b9. One shared draw per nonzero ordered amplitude, in
 * component order; rounded deltas added after all draws. No clamp/normalize.
 * Same516-byte/disjoint/error contract; no allocation or list changes. */
int messiah_particle_init_spread(uint8_t *record,size_t size,MessiahAnimationRandom *random);
/* Original43b31f..43b8ed: baseline positions, signed word perturbations,
 * angular seeds, accumulators. Original shared166 gate for all axes retained. */
int messiah_particle_init_angles(uint8_t *record,size_t size,MessiahAnimationRandom *random);
/* All four numeric stages in original order, atomically publishing record/RNG.
 * Input is already transformed and resource-bound at original439db0 entry.
 * Does not allocate, resolve visibility/resources, own pointers or publish lists. */
int messiah_particle_init_numeric(uint8_t *record,size_t size,uint32_t image_frames,
    MessiahAnimationRandom *random);
/* Original43b242..43b317 vector preparation. Optional column-major affine
 * matrix[12]; null matrix or recordfa bypasses transformation. Position gets
 * translation, direction does not. Also initializes1f2 and conditionalcd
 * history fields. Disjoint inputs; no RNG/resources/list changes. */
int messiah_particle_init_vectors(uint8_t *record,size_t size,
    const float position[3],const float direction[3],const float *matrix);
typedef struct {
    MessiahCmpSpan template_record,header,image_path; /* Borrowed CMP spans. */
    uint16_t header_id,header_flags,radius;
} MessiahParticleImageSpec;
/* Resolve the image branch of43af10 from immutable CMP data. Validates the
 * entire CMP, ignores serialized pointer slots. 0 resolved,1 rejected by
 * header flags30, -2 non-image/zero-ID branch needing another resource path,
 * -1 invalid/missing data. Output unchanged unless0. Disjoint input/output.
 * No resource loading, caching, template mutation or eligibility decisions. */
int messiah_particle_image_spec(const uint8_t *cmp,size_t size,size_t index,
    MessiahParticleImageSpec *out);
typedef struct {
    size_t program_ordinal;
    MessiahCmpSpan descriptors,vectors;
    uint16_t variable_count,vector_count;
    int16_t actor_id;
} MessiahParticleScriptSpec;
/* Original override43bbe0 uses signed actor ID lookup440650. Resolve program
 * and initial variable spans, not live instance variables. Particles copy only
 * descriptors; vector payloads must remain shared through owned template state.
 * 0 resolved,1 disabled(override -1),-1 missing/invalid/out-of-range. Output
 * preserved unless0. No vector deep copy, program execution or allocation. */
int messiah_particle_script_spec(const uint8_t *cmp,size_t size,int32_t actor_id,
    MessiahParticleScriptSpec *out);
typedef struct MessiahParticleScriptResource MessiahParticleScriptResource;
typedef struct MessiahParticleScriptState MessiahParticleScriptState;
/* Owned initial descriptors plus shared mutable vector payloads. Source CMP can
 * be freed; program ordinal is metadata only (no compiled program ownership).
 * Create once per descriptor identity and reuse for all its particles.
 * Budget covers resource allocation; 0 success,1 disabled,-1 invalid,-2 budget,
 * -3 allocation. Output unchanged on failure. Single-threaded references. */
int messiah_particle_script_resource_create(const uint8_t *cmp,size_t size,
    int32_t actor_id,size_t budget,MessiahParticleScriptResource **out);
void messiah_particle_script_resource_release(MessiahParticleScriptResource *resource);
/* Own descriptor copy, retain shared resource; no vector copies. */
int messiah_particle_script_state_create(MessiahParticleScriptResource *resource,
    MessiahParticleScriptState **out);
void messiah_particle_script_state_destroy(MessiahParticleScriptState *state);
/* Borrow mutable count*8 descriptor bytes. Vector entries hold checked offsets
 * into shared resource storage, never pointers. Only valid until state destroy.
 * Do not use MessiahActorVariables' single-buffer vector resolver on this table. */
int messiah_particle_script_table(MessiahParticleScriptState *state,
    uint8_t **descriptors,size_t *count,size_t *program_ordinal);
/* Borrow shared mutable12-byte vector. Same resource+offset means same payload
 * across states. Invalid type/index/offset preserves output. */
int messiah_particle_script_vector(MessiahParticleScriptState *state,size_t index,
    uint8_t **vector);
/* Shared script resource identity within one immutable CMP. The cache owns
 * one reference per signed actor ID, using the first matching descriptor.
 * Source CMP is borrowed until cache destruction; retained states survive it.
 * Capacity bounds entries; resource_budget bounds each owned resource. */
typedef struct MessiahParticleScriptCache MessiahParticleScriptCache;
int messiah_particle_script_cache_create(const uint8_t *cmp,size_t size,
    size_t capacity,size_t resource_budget,MessiahParticleScriptCache **out);
void messiah_particle_script_cache_destroy(MessiahParticleScriptCache *cache);
/* Borrow cached resource; create a state before destroying cache to retain it.
 * 0 success,1 disabled,-1 invalid/missing,-2 capacity/budget,-3 allocation.
 * No eviction; failure leaves output/cache unchanged. */
int messiah_particle_script_cache_get(MessiahParticleScriptCache *cache,int32_t actor_id,
    MessiahParticleScriptResource **out);
/* One cache per immutable CMP lifetime. Entries key by resolved header, so
 * templates sharing that header share one decoded image. Single-threaded;
 * loader must not reenter/destroy this cache. CMP and context outlive cache. */
typedef struct MessiahParticleImageCache MessiahParticleImageCache;
/* Load a new owning image reference from the supplied spec. Cache takes that
 * reference; any nonnull returned image is released even on loader error.
 * Loader owns file access, palette policy and per-image allocation budget. */
typedef int (*MessiahParticleImageLoader)(void *context,const uint8_t *cmp,
    size_t size,const MessiahParticleImageSpec *spec,MessiahPikImage **out);
int messiah_particle_image_cache_create(const uint8_t *cmp,size_t size,
    size_t capacity,MessiahParticleImageLoader loader,void *context,
    MessiahParticleImageCache **out);
void messiah_particle_image_cache_destroy(MessiahParticleImageCache *cache);
/* Borrow image until cache destruction; retain it for longer lifetimes.
 * Metadata resolution return codes preserved; -3 capacity/allocation,
 * -4 loader failure. No callback on cache hit or preflight failure.
 * Failed loads are not cached; both outputs preserved on all errors. */
int messiah_particle_image_cache_get(MessiahParticleImageCache *cache,size_t index,
    MessiahParticleImageSpec *spec,MessiahPikImage **image);
/* Host/PS4 ownership container. Prepared records are at439db0 entry, after
 * eligibility/transforms/resource resolution. This is not the full43af10 entry.
 * Legacy pointer slots remain opaque; native pointers are stored separately.
 * Single-threaded; capacity bounds live particles. No implicit eviction. */
typedef struct MessiahParticleList MessiahParticleList;
typedef struct MessiahParticle MessiahParticle;
int messiah_particle_list_create(size_t capacity,MessiahParticleList **out);
void messiah_particle_list_destroy(MessiahParticleList *list);
/* Copy prepared bytes, retain image, initialize numeric state, then prepend.
 * 0 success,-1 invalid,-2 capacity,-3 allocation/retain failure.
 * Failure preserves list, RNG and *out. Caller retains its image ownership.
 * No external callbacks occur while publication/initialization is in progress. */
int messiah_particle_list_insert(MessiahParticleList *list,
    const uint8_t *prepared,size_t size,MessiahPikImage *image,
    MessiahAnimationRandom *random,const MessiahParticle **out);
/* Same insertion, additionally creates per-particle script state. Null script
 * disables it. Resource's caller reference remains owned by caller. */
int messiah_particle_list_insert_script(MessiahParticleList *list,
    const uint8_t *prepared,size_t size,MessiahPikImage *image,
    MessiahParticleScriptResource *script,MessiahAnimationRandom *random,
    const MessiahParticle **out);
/* Borrow state until particle removal; null if disabled. */
MessiahParticleScriptState *messiah_particle_script(const MessiahParticle *particle);
const MessiahParticle *messiah_particle_list_first(const MessiahParticleList *list);
const MessiahParticle *messiah_particle_next(const MessiahParticle *particle);
/* Borrowed516 bytes, valid until removal/destruction. */
const uint8_t *messiah_particle_record(const MessiahParticle *particle);
int messiah_particle_frame(const MessiahParticle *particle,size_t frame,MessiahPikFrameView *view);
/* Only live handles are valid. Wrong-list membership returns-1 unchanged. */
int messiah_particle_list_remove(MessiahParticleList *list,const MessiahParticle *particle);
typedef struct {
    size_t template_index;
    MessiahParticleIdentity identity;
    float position[3],direction[3];
    const float *matrix; /* Selected spawn transform; nullable. */
    float value4f7124,value5bce18;
} MessiahParticleSpawn;
typedef struct {
    uint32_t token;
    uint8_t present,enabled,loaded,transform_visibility;
    float visibility_matrix[12]; /* Owner root only when original path uses it. */
} MessiahParticleSpawnScene;
typedef struct {
    void *context;
    /* Supply current bound-header image token and resolved metadata on misses.
     * Return0 even for a missing/rejected header so native binding records its
     * original partial mutations. Borrowed image required only on success.
     * Services own persistent image/script caches and source identity. */
    int (*image)(void *,size_t,const uint8_t *,uint32_t *,MessiahParticleImageBinding *,MessiahPikImage **);
    /* Perform actual owner/fallback selection. Called AFTER image binding. */
    int (*scene)(void *,uint32_t,uint16_t,MessiahParticleSpawnScene *);
    /* Actual visibility service, not a default-true fallback. */
    int (*visible)(void *,uint32_t,const float *,float,int8_t *);
    int (*script)(void *,int32_t,MessiahParticleScriptBinding *,MessiahParticleScriptResource **);
} MessiahParticleSpawnServices;
/* Compose original image-branch constructor in stage order. Mutable template
 * persists between calls. Services must not reenter/mutate list,template,RNG.
 * 0 created,1 silent/resource reject,2 counted reject,-2 unsupported resource,
 * -3 capacity/allocation,-1 invalid/missing service. Only0 sets *out. RNG/list
 * unchanged on rejection/error; template/cache side effects intentionally remain.
 * Counter wraps as uint32. Identity tokens are caller-managed opaque IDs.
 * No profiling counters, non-image path, scheduler, GPU or VM dispatch implied. */
int messiah_particle_spawn(MessiahParticleList *list,uint8_t *template_record,size_t size,
    const MessiahParticleSpawn *request,const MessiahParticleSpawnServices *services,
    MessiahAnimationRandom *random,uint32_t *rejected,const MessiahParticle **out);
/* Original43ef60 with prepared clipping planes. Null scene_planes selects
 * five camera planes (null/current scene); otherwise four scene planes apply
 * and the camera fifth-plane result is discarded. No plane normalization or
 * radius clamping. Boundary distance==-radius and unordered comparisons reject.
 * 0 evaluated,-1 invalid pointers (output preserved). Does not build lazy
 * scene clipping planes47e040 or infer the current camera/scene. */
int messiah_particle_visibility(const float position[3],float radius,
    const float camera_planes[5][4],const float (*scene_planes)[4],int8_t *visible);
/* Original47e040 plane construction. bounds are signed model words34,36,38,3a;
 * projection is camera+a8; rotation is nine row-major floats camera+b0;
 * origin is camera+40. Preserves original double normalization of first ray.
 * Outputs four world planes corresponding to clip+4c..7c. No scene allocation,
 * cache invalidation or camera inference. 0 success,-1 null (output preserved). */
int messiah_particle_scene_planes(const int16_t bounds[4],float projection,
    const float rotation[9],const float origin[3],float planes[4][4]);
#endif
