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
#endif
