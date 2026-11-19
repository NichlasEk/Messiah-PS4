#ifndef MESSIAH_VECTOR_H
#define MESSIAH_VECTOR_H
#include "messiah_actor.h"
#include "messiah_light.h"
#include "messiah_actor_pending.h"
typedef struct {
    float position[3],angles[3];
    int32_t actor_id,script;
    const uint8_t *scene_name;
    size_t scene_length; /* Excludes NUL; borrowed serialized string. */
    uint8_t startup,has_script;
} MessiahScriptInitActor;
/* Type2 InitActor451460. Negative raw position descriptor selects the special
 * player startup/restore path; it does not read a position vector. Resolves
 * angles selector2, actor ID signedword selector4, position selector1 when used.
 * Serialized optional scene string is bounded; no original pointer is read.
 * Decoding alone does not apply the original post-command angle Y -=2048. */
int messiah_script_init_actor_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,MessiahScriptInitActor *out);
typedef struct {
    MessiahActorVariables *locals,*globals;
    MessiahPendingActors *pending;
    uint32_t current_scene;
    void *context;
    /* Read-only scene lookup; token0 may represent original null result. */
    int (*scene_lookup)(void *,const uint8_t *name,size_t length,uint32_t *scene);
    /* Must implement actual startup/restore, not substitute a pending enqueue.
     * Must leave external state unchanged on failure and preserve variables. */
    int (*startup)(void *,int32_t actor_id,const float angles[3]);
} MessiahScriptInitActorContext;
/* Script service adapter: pending creation or explicit startup service, then
 * writes angle Y -=2048 in its original owned variable. Missing service/errors
 * fail without angle writes. Caller services must not alter variable storage. */
int messiah_script_init_actor_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *active_scope);
/* Owned local/global variable buffers; active CallSub parameter table is
 * borrowed. Type18 sub8 copies the12 inline payload bytes (56-byte operation; only the first12 payload bytes are copied),
 * ignoring the serialized pointer at+12. Other supported subcodes use32 bytes.
 * Type18 sub15 copies known current actor position into a vector;
 * sub25/26/27 copy vector X/Y/Z bits into a scalar descriptor. Sub32 copies
 * a second vector; sub10 adds it componentwise (source word2 selector2).
 * Sub33 uses signedword2 angle selector2 and float4 length selector4 to set
 * (-sin(angle)*length,0,cos(angle)*length), with original4096-unit angle scale.
 * Sub12 multiplies components. Sub41 rotates X/Z by degrees from selector2.
 * Binary operations preserve original sequential component alias behavior. Returns -1
 * without writes for unsupported operations, unknown position, invalid spans,
 * immediate parameter destinations or non-scalar copy destinations.
 * Parameter indices outside [0,65535] fail rather than original wrap/overread. */
int messiah_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,const MessiahActorPosition *position);
int messiah_actor_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,const uint8_t *parameters,
    size_t count,const MessiahActorPosition *position,uint32_t flags);
struct MessiahParticleScriptState;
typedef struct {
    struct MessiahParticleScriptState *state;
    MessiahActorVariables *globals;
    const MessiahActorPosition *position;
} MessiahParticleVectorContext;
/* vector_operation service for particle split-storage locals. Active scalar
 * scope must match state's descriptor table and provided globals. CallSub
 * parameter remapping is honored; globals retain ordinary actor layout.
 * Executes the same supported type18 subset as messiah_vector_operation. */
int messiah_particle_vector_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope);
typedef struct {
    uint32_t template_index;
    float vectors[2][3]; /* word10 selector1, word2 selector2, before transforms. */
    int32_t override_value;
    int16_t transform_selector; /* 0 root, positive bone; negative special modes. */
    uint8_t mode;
} MessiahScriptParticle;
/* Type29 raw operands only. Caller must honor model/camera eligibility before
 * decoding, apply transform selection and execute43af10; this creates nothing.
 * Signed dword12 is converted to float before scalar selector4 resolution.
 * Returns0 or-1, preserving output on invalid spans/references/types. */
int messiah_script_particle_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,MessiahScriptParticle *out);
typedef struct {
    uint32_t template_index;
    float selector,position[3],color[3],direction[3],radius;
} MessiahScriptLight;
/* Type30 operands at45ba40: vectors selectors1/2/4, scalar radius selector8.
 * Original constructor overreads a fourth float from a12B color allocation;
 * only the three defined components are returned here. No registry mutation.
 * 0 success,-1 malformed/reference/type/nonfinite; output failure atomic. */
int messiah_script_light_decode(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,MessiahScriptLight *out);
typedef struct {
    MessiahActorVariables *locals,*globals;
    MessiahLightRegistry *registry;
    const uint8_t *templates;
    size_t template_bytes;
    uint32_t next_id,owner;
    float gate;
    const float *actor_position,*bones;
    size_t bone_count,budget;
} MessiahScriptLightContext;
/* MessiahScriptCalls.light_operation adapter, with active CallSub parameters.
 * Uses safe zero for undefined fourth color float (original12B overread).
 * Creates or intentionally skips; next_id advances only on creation, zero
 * denotes exhausted IDs. Returns0 on handled command, negative on failure. */
int messiah_script_light_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *active_scope);
#endif
