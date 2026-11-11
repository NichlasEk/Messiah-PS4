#ifndef MESSIAH_PLAY_LANDING_H
#define MESSIAH_PLAY_LANDING_H
#include "messiah_actor.h"
#include "messiah_camera.h"
typedef struct PlayLanding PlayLanding;
/* Borrow immutable CMP until destruction; owns compiled landing/flap subroutines and globals. */
PlayLanding *play_landing_create(const uint8_t *cmp, size_t size);
void play_landing_destroy(PlayLanding *script);
/* Execute original Sub_InAirCheckGround2583 and its real nested calls.
 * Caller supplies prototype ground contact; other queries read actor state.
 * Earlier script effects may remain on service failure. Camera writes are
 * retained properties, not a claim of original camera rendering. */
int play_landing_run(PlayLanding *script, MessiahActorInstance *actor, int grounded,
                     int (*spawn_action)(void *, uint32_t), void *context);
/* Full compiled Sub_BobFlapControl2672. Own-phase query17, Move and SetFrame;
 * strength is the mutable float parameter. Output staged until success. */
int play_flap_run(PlayLanding *script,uint32_t *phase,float *strength,float movement[3]);
/* Compiled Sub_Jump2641 with Bob's six parameters and nested InitFall2637.
 * Uses actor trigger/end flags and supplied phase. Caller owns jump eligibility,
 * movement integration and input/contact publication. Earlier actor/global
 * effects may remain on failure, as with play_landing_run. */
int play_jump_run(PlayLanding *script, MessiahActorInstance *actor, uint32_t phase,
                  float *press_counter, float *downward_pull, float movement[3],
                  int (*spawn_action)(void *,uint32_t), void *context);
const MessiahCameraState *play_landing_camera(const PlayLanding *script);
#endif
