#ifndef MESSIAH_VECTOR_H
#define MESSIAH_VECTOR_H
#include "messiah_actor.h"
#include "messiah_light.h"
/* Owned local/global variable buffers; active CallSub parameter table is
 * borrowed. Type18 sub15 copies known current actor position into a vector;
 * sub25/26/27 copy vector X/Y/Z bits into a scalar descriptor. Returns -1
 * without writes for unsupported operations, unknown position, invalid spans,
 * immediate parameter destinations or non-scalar copy destinations.
 * Parameter indices outside [0,65535] fail rather than original wrap/overread. */
int messiah_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,const MessiahActorPosition *position);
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
