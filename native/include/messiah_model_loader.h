#ifndef MESSIAH_MODEL_LOADER_H
#define MESSIAH_MODEL_LOADER_H
#include "messiah_actor.h"
#include "messiah_dcr_model.h"
/* Platform file provider. kind0 = DCR, kind1 = independent material cache.
 * The validated spec/path borrows CMP storage for this call only. On success
 * return a nonempty borrowed blob; release is called exactly once for it.
 * On failure provider retains responsibility for its allocations. No callbacks
 * may mutate CMP. Cache naming and case-insensitive lookup belong to provider. */
typedef int (*MessiahModelRead)(void *context,const MessiahHeaderModelSpec *spec,
    unsigned kind,const uint8_t **bytes,size_t *size);
typedef void (*MessiahModelRelease)(void *context,const uint8_t *bytes);
/* Load dependency source before child, retaining only the current source.
 * Child copies shared material storage; final model owns all of its bytes.
 * depth/options are explicit caller settings, not inferred graphics quality.
 * Budget bounds plan allocation and each model operation separately, not
 * peak memory or provider file buffers. Failure preserves *out and releases
 * temporary models/blobs. No GPU upload, actor creation or cache persistence.
 * Return0/-1 invalid or provider failure/-2 budget/-3 allocation. */
int messiah_actor_model_load(const uint8_t *cmp,size_t size,int32_t actor_id,
    unsigned depth,unsigned options,size_t budget,MessiahModelRead read,
    MessiahModelRelease release,void *context,MessiahModel **out);
#endif
