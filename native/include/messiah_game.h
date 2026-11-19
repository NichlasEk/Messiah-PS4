#ifndef MESSIAH_GAME_H
#define MESSIAH_GAME_H
#include <stddef.h>
#include <stdint.h>
/* Shared game snapshot, not an actor or a full scheduler. Unknown fields fail
 * query instead of silently acting as zero. Hosts restore/set known snapshots. */
typedef struct { uint32_t counter,valid;uint8_t ai_vision;uint32_t cheat_codes[3],cheat_keys,script_flags;int32_t last_script_flag;uint32_t level_index;uint8_t camera_override;uint32_t script_random[3];uint32_t initiated_flags; } MessiahGameState;
enum { MESSIAH_GAME_COUNTER=1, MESSIAH_GAME_AI_VISION=2, MESSIAH_GAME_CHEAT_CODES=4, MESSIAH_GAME_CHEAT_KEYS=8, MESSIAH_GAME_SCRIPT_FLAGS=16, MESSIAH_GAME_LAST_SCRIPT_FLAG=32, MESSIAH_GAME_LEVEL_INDEX=64, MESSIAH_GAME_CAMERA_OVERRIDE=128, MESSIAH_GAME_SCRIPT_RANDOM=256, MESSIAH_GAME_INITIATED_FLAGS=512 };
/* Explicit snapshot of original5d44cc/c8/c4; query consumes masked bits. */
int messiah_game_cheats_set(MessiahGameState *game,const uint32_t codes[3]);
int messiah_game_cheat_query(MessiahGameState *game,int16_t id,int32_t mask,int32_t *value);
/* Original4f710c, consumed by47b44e AIVision debug label. No perception effect. */
int messiah_game_ai_vision_set(MessiahGameState *game,uint8_t enabled);
/* Original4fdb50 debug-key mode; preserve full integer, not a key mask. */
int messiah_game_cheat_keys_set(MessiahGameState *game,uint32_t value);
/* Query79 sign-extends original7fddb8 byte and ignores mask. Explicit snapshot;
 * separate from view mode4f89d0 and script flags4fdb18. */
/* Original4408d0 state in address order4f70f4/f8/fc, distinct from animation
 * and CRT AI generators. Query6 consumes one step, returns byte*100/256.
 * Unknown snapshot/invalid output fails without advancing. */
/* Raw4408d0 return: arithmetic signed high16; address-ordered state. */
int32_t messiah_script_random_next(uint32_t words[3]);
int messiah_game_random_set(MessiahGameState *game,const uint32_t words[3]);
int messiah_game_random_query(MessiahGameState *game,int32_t *value);
int messiah_game_camera_override_set(MessiahGameState *game,uint8_t value);
int messiah_game_counter_set(MessiahGameState *game,uint32_t value);
/* Isolated original463724 counter stage, modulo32 bits. Not a complete tick;
 * the host calls it after the eligible global-script/input stage, once only. */
int messiah_game_counter_advance(MessiahGameState *game);
/* Shared4fdb18 snapshot; distinct from camera override7fdb18. */
int messiah_game_script_flags_set(MessiahGameState *game,uint32_t flags);
/* Call135 raw mode8/36 set bit and last5ce310,38 clears bit only; others no-op.
 * x86 shift count is masked to5 bits. Known flags required for mutations. */
int messiah_game_script_flag(MessiahGameState *game,uint16_t mode,int16_t bit);
/* Query103: mask-1 returns whole flags; otherwise tests1<<(mask&31) and
 * returns original mask when set,0 otherwise. Non-consuming, known snapshot. */
/* Independent4fdb1c snapshot; query27 ignores mask, never derives from flags. */
int messiah_game_level_index_set(MessiahGameState *game,uint32_t index);
/* Isolated443789..4437a8 index/flags stage, not full level initialization. */
int messiah_game_level_index_initialize(MessiahGameState *game,int8_t index);
/* Queries28/77 ignore mask, read715390/4fdb50 without consuming state. */
int messiah_game_query(const MessiahGameState *game,int16_t id,int32_t mask,int32_t *value);
/* Separate5ce314 bitset and shared5ce310 last-index snapshot. Query104 reads
 * last ignoring mask;105 returns mask when its masked bit is set, otherwise0.
 * Query105 mask-1 tests bit31, unlike query103 whole-mask semantics. */
int messiah_game_initiated_set(MessiahGameState *,uint32_t flags,int32_t last);
/* Call136 raw signed word8: clear last index, OR1<<(bit&31). */
int messiah_game_script_initiated(MessiahGameState *,int16_t bit);
#endif
