#ifndef MESSIAH_GAME_H
#define MESSIAH_GAME_H
#include <stddef.h>
#include <stdint.h>
/* Shared game snapshot, not an actor or a full scheduler. Unknown fields fail
 * query instead of silently acting as zero. Hosts restore/set known snapshots. */
typedef struct { uint32_t counter,valid;uint8_t ai_vision;uint32_t cheat_codes[3]; } MessiahGameState;
enum { MESSIAH_GAME_COUNTER=1, MESSIAH_GAME_AI_VISION=2, MESSIAH_GAME_CHEAT_CODES=4 };
/* Explicit snapshot of original5d44cc/c8/c4; query consumes masked bits. */
int messiah_game_cheats_set(MessiahGameState *game,const uint32_t codes[3]);
int messiah_game_cheat_query(MessiahGameState *game,int16_t id,int32_t mask,int32_t *value);
/* Original4f710c, consumed by47b44e AIVision debug label. No perception effect. */
int messiah_game_ai_vision_set(MessiahGameState *game,uint8_t enabled);
int messiah_game_counter_set(MessiahGameState *game,uint32_t value);
/* Isolated original463724 counter stage, modulo32 bits. Not a complete tick;
 * the host calls it after the eligible global-script/input stage, once only. */
int messiah_game_counter_advance(MessiahGameState *game);
/* Query28 ignores mask, reads original global715390 as signed integer bits. */
int messiah_game_query(const MessiahGameState *game,int16_t id,int32_t mask,int32_t *value);
#endif
