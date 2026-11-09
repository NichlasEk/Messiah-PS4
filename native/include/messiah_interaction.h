#ifndef MESSIAH_INTERACTION_H
#define MESSIAH_INTERACTION_H
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint64_t handle;
    float position[3];
    uint32_t ai_mask; /* candidate258->168 */
    uint8_t type,scene_present,scene_enabled,has_ai;
} MessiahInteractionCandidate;
typedef struct {
    size_t selected; /* SIZE_MAX absent; index in supplied original list order. */
    double point[3],distance_squared;
    uint8_t raised;
} MessiahInteractionSelection;
/* Original44a0d0 through44a314 selection only. Matrix is actor78, class AI160.
 * Handles denote actual identities; caller supplies ordered actor270 list.
 * Excluded handle0 means none (Call0 always supplies none). Closest strictly
 * below14400, first tie. Raised flag follows original pre-exclusion assignment,
 * even if that candidate is excluded. No ray, attachment, or actor mutations.
 * Finite used inputs required. -1 invalid, -2 count exceeds budget; output
 * unchanged on failure. Owner/scene lifetime and identity validity are external. */
int messiah_interaction_select(const MessiahInteractionCandidate *candidates,size_t count,
    uint64_t observer,uint64_t excluded,const float position[3],const float matrix[12],
    uint32_t ai_class,uint8_t is_player,int16_t type_mask,size_t budget,
    MessiahInteractionSelection *out);
typedef int (*MessiahInteractionRay)(void *context,uint64_t scene,int32_t kind,
    const float start[3],const float end[3],uint32_t *flags);
typedef struct {
    MessiahInteractionSelection selection;
    uint32_t collision_flags;
    uint8_t ready; /* A selected candidate with clear ray still needs effects. */
} MessiahInteractionProbe;
/* Compose selection and44a31e..44a3a7 visibility gate. Calls actual scene service
 * with kind1 only when a candidate exists. Any nonzero collision flags block.
 * Start point spills to float BEFORE optional +65Y (then another float spill).
 * No candidate succeeds without ray. Missing required ray returns-3; other
 * service errors propagate. Failure preserves output, not external ray side
 * effects. ready=1 is NOT successful interaction/attachment completion. */
int messiah_interaction_probe(const MessiahInteractionCandidate *candidates,size_t count,
    uint64_t observer,uint64_t excluded,const float position[3],const float matrix[12],
    uint32_t ai_class,uint8_t is_player,int16_t type_mask,size_t budget,
    uint64_t scene,MessiahInteractionRay ray,void *context,MessiahInteractionProbe *out);
#endif
