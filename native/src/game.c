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
    if (!game || !value) return -1;
    uint32_t bits;
    if (id==28 && (game->valid&MESSIAH_GAME_COUNTER)) bits=game->counter;
    else if (id==77 && (game->valid&MESSIAH_GAME_CHEAT_KEYS)) bits=game->cheat_keys;
    else return -1;
    *value=bits<UINT32_C(0x80000000)?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(4294967296));
    return 0;
}

int messiah_game_ai_vision_set(MessiahGameState *game,uint8_t enabled) {
    if (!game) return -1;
    game->ai_vision=enabled!=0;game->valid|=MESSIAH_GAME_AI_VISION;return 0;
}

int messiah_game_cheats_set(MessiahGameState *game,const uint32_t codes[3]) {
    if (!game || !codes) return -1;
    for (unsigned i=0;i<3;++i) game->cheat_codes[i]=codes[i];
    game->valid|=MESSIAH_GAME_CHEAT_CODES;return 0;
}
int messiah_game_cheat_query(MessiahGameState *game,int16_t id,int32_t mask,int32_t *value) {
    if (!game || !value || !(game->valid&MESSIAH_GAME_CHEAT_CODES)) return -1;
    unsigned index;
    if (id==5) index=0;else if (id==10) index=1;else if (id==11) index=2;else return -1;
    uint32_t bits=game->cheat_codes[index]&(uint32_t)mask;
    *value=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
    game->cheat_codes[index]&=~(uint32_t)mask;return 0;
}

int messiah_game_cheat_keys_set(MessiahGameState *game,uint32_t value) {
    if (!game) return -1;
    game->cheat_keys=value;game->valid|=MESSIAH_GAME_CHEAT_KEYS;return 0;
}
