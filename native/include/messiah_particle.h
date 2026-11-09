#ifndef MESSIAH_PARTICLE_H
#define MESSIAH_PARTICLE_H
#include "messiah_action_animation.h"
/* Original43b9e8..43baa3 final numeric initialization stage on a516-byte
 * particle record. Legacy pointer slots are opaque and never dereferenced.
 * Caller passes resolved image frame count; required only for random frame
 * mode (record148!=0 &&149==0). Shared animation RNG is consumed1 or2 times.
 * Earlier constructor stages, resource ownership and list publication are
 * separate. 0 success,-1 invalid; on failure both record and RNG unchanged.
 * Buffers/state must be disjoint; record is exactly516bytes. */
int messiah_particle_init_tail(uint8_t *record,size_t size,
    uint32_t image_frames,MessiahAnimationRandom *random);
#endif
