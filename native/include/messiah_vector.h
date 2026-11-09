#ifndef MESSIAH_VECTOR_H
#define MESSIAH_VECTOR_H
#include "messiah_actor.h"
/* Owned local/global variable buffers; active CallSub parameter table is
 * borrowed. Type18 sub15 copies known current actor position into a vector;
 * sub25/26/27 copy vector X/Y/Z bits into a scalar descriptor. Returns -1
 * without writes for unsupported operations, unknown position, invalid spans,
 * immediate parameter destinations or non-scalar copy destinations.
 * Parameter indices outside [0,65535] fail rather than original wrap/overread. */
int messiah_vector_operation(const uint8_t *op,size_t size,
    MessiahActorVariables *locals,MessiahActorVariables *globals,
    const uint8_t *parameters,size_t parameter_count,const MessiahActorPosition *position);
#endif
