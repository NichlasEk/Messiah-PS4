#include "messiah_game.h"
int messiah_game_camera_override_set(MessiahGameState *game,uint8_t value) {
    if (!game) return -1;
    game->camera_override=value;game->valid|=MESSIAH_GAME_CAMERA_OVERRIDE;return 0;
}
int messiah_game_counter_set(MessiahGameState *game,uint32_t value) {
    if (!game) return -1;
    game->counter=value;game->valid|=MESSIAH_GAME_COUNTER;return 0;
}
int messiah_game_counter_advance(MessiahGameState *game) {
    if (!game || !(game->valid&MESSIAH_GAME_COUNTER)) return -1;
    ++game->counter;return 0;
}
int messiah_game_query(const MessiahGameState *game,int16_t id,int32_t mask,int32_t *value) {
    if (!game || !value) return -1;
    uint32_t bits;
    if (id==27 && (game->valid&MESSIAH_GAME_LEVEL_INDEX)) bits=game->level_index;
    else if (id==28 && (game->valid&MESSIAH_GAME_COUNTER)) bits=game->counter;
    else if (id==77 && (game->valid&MESSIAH_GAME_CHEAT_KEYS)) bits=game->cheat_keys;
    else if (id==79 && (game->valid&MESSIAH_GAME_CAMERA_OVERRIDE)) {
        *value=game->camera_override<128?game->camera_override:(int32_t)game->camera_override-256;return 0;
    }
    else if (id==104 && (game->valid&MESSIAH_GAME_LAST_SCRIPT_FLAG)) {
        *value=game->last_script_flag;return 0;
    }
    else if (id==105 && (game->valid&MESSIAH_GAME_INITIATED_FLAGS)) {
        *value=(game->initiated_flags&(UINT32_C(1)<<((uint32_t)mask&31)))?mask:0;return 0;
    }
    else if (id==103 && (game->valid&MESSIAH_GAME_SCRIPT_FLAGS)) {
        if (mask==-1) bits=game->script_flags;
        else { *value=(game->script_flags&(UINT32_C(1)<<((uint32_t)mask&31)))?mask:0;return 0; }
    }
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

int messiah_game_script_flags_set(MessiahGameState *game,uint32_t flags) {
    if (!game) return -1;
    game->script_flags=flags;game->valid|=MESSIAH_GAME_SCRIPT_FLAGS;return 0;
}
int messiah_game_script_flag(MessiahGameState *game,uint16_t mode,int16_t bit) {
    if (!game) return -1;
    if (mode!=8 && mode!=36 && mode!=38) return 0;
    if (!(game->valid&MESSIAH_GAME_SCRIPT_FLAGS)) return -1;
    uint32_t mask=UINT32_C(1)<<((uint32_t)bit&31);
    if (mode==38) game->script_flags&=~mask;
    else {game->script_flags|=mask;game->last_script_flag=bit;game->valid|=MESSIAH_GAME_LAST_SCRIPT_FLAG;}
    return 0;
}

int messiah_game_level_index_set(MessiahGameState *game,uint32_t index) {
    if (!game) return -1;
    game->level_index=index;game->valid|=MESSIAH_GAME_LEVEL_INDEX;return 0;
}
int messiah_game_level_index_initialize(MessiahGameState *game,int8_t index) {
    if (!game) return -1;
    game->level_index=(uint32_t)(int32_t)index;
    game->script_flags=UINT32_C(1)<<((uint32_t)(int32_t)index&31);
    game->valid|=MESSIAH_GAME_LEVEL_INDEX|MESSIAH_GAME_SCRIPT_FLAGS;return 0;
}

int messiah_game_random_set(MessiahGameState *game,const uint32_t words[3]) {
    if (!game || !words) return -1;
    for (unsigned i=0;i<3;++i) game->script_random[i]=words[i];
    game->valid|=MESSIAH_GAME_SCRIPT_RANDOM;return 0;
}
int messiah_game_random_query(MessiahGameState *game,int32_t *value) {
    if (!game || !value || !(game->valid&MESSIAH_GAME_SCRIPT_RANDOM)) return -1;
    int32_t raw=messiah_script_random_next(game->script_random);
    *value=(int32_t)(((uint32_t)raw&255)*100/256);return 0;
}

int32_t messiah_script_random_next(uint32_t words[3]) {
    uint32_t a=words[1],b=words[2],next=(a^b)+words[0];
    a-=b^next;b+=a+next;
    words[0]=next;words[1]=a;words[2]=b;
    uint32_t high=a>>16;return high<32768?(int32_t)high:(int32_t)high-65536;
}

int messiah_game_initiated_set(MessiahGameState *game,uint32_t flags,int32_t last) {
    if (!game) return -1;
    game->initiated_flags=flags;game->last_script_flag=last;
    game->valid|=MESSIAH_GAME_INITIATED_FLAGS|MESSIAH_GAME_LAST_SCRIPT_FLAG;return 0;
}
int messiah_game_script_initiated(MessiahGameState *game,int16_t bit) {
    if (!game || !(game->valid&MESSIAH_GAME_INITIATED_FLAGS)) return -1;
    game->last_script_flag=0;game->valid|=MESSIAH_GAME_LAST_SCRIPT_FLAG;
    game->initiated_flags|=UINT32_C(1)<<((uint32_t)bit&31);return 0;
}
