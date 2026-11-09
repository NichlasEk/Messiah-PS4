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
#endif
