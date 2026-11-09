#include "messiah_game.h"
int messiah_game_counter_set(MessiahGameState *game,uint32_t value) {
    if (!game) return -1;
    game->counter=value;game->valid|=MESSIAH_GAME_COUNTER;return 0;
}
int messiah_game_counter_advance(MessiahGameState *game) {
    if (!game || !(game->valid&MESSIAH_GAME_COUNTER)) return -1;
    ++game->counter;return 0;
}
int messiah_game_query(const MessiahGameState *game,int16_t id,int32_t mask,int32_t *value) {
    (void)mask;
    if (!game || !value || id!=28 || !(game->valid&MESSIAH_GAME_COUNTER)) return -1;
    *value=game->counter<UINT32_C(0x80000000)?(int32_t)game->counter:
        (int32_t)((int64_t)game->counter-INT64_C(4294967296));
    return 0;
}

int messiah_game_ai_vision_set(MessiahGameState *game,uint8_t enabled) {
    if (!game) return -1;
    game->ai_vision=enabled!=0;game->valid|=MESSIAH_GAME_AI_VISION;return 0;
}
