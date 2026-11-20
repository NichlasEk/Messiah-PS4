#ifndef MESSIAH_PLAY_RADIATION_DEMO_H
#define MESSIAH_PLAY_RADIATION_DEMO_H
#include "play_model.h"
#include "play_audio.h"
#include <stdio.h>

/* scene2 sets Help14 while outside RADMSG and clears it after requesting sample 560. */
typedef enum { RADIATION_NONE, RADIATION_ENTRY, RADIATION_RETURN, RADIATION_EXPOSURE } CargoRadiationRoute;
typedef struct {
    unsigned ticks;
    int health;
} CargoExposure;
typedef struct {
    PlaySampleTrace sound;
    unsigned entries, exits, entry_tick;
    int ready, armed;
} CargoRadiationPass;

static inline int cargo_radiation_observe(CargoRadiationPass *pass,PlayModel *model,unsigned tick,FILE *log) {
    double bits;
    if (play_model_global_scalar(model,299,&bits)) return -1;
    int armed=((uint32_t)bits&0x2000)!=0;
    if (!pass->ready) {
        pass->ready=armed;
    } else if (armed!=pass->armed) {
        if (armed) ++pass->exits;
        else {++pass->entries;pass->entry_tick=tick;}
        if (log) fprintf(log,"RADMSG tick=%u armed=%d entries=%u exits=%u requests=%u starts=%u\n",
            tick,armed,pass->entries,pass->exits,pass->sound.requests,pass->sound.starts);
    }
    pass->armed=armed;
    return 0;
}

static inline int cargo_exposure_observe(CargoExposure *exposure,const CargoRadiationPass *pass,
    PlayModel *model,uint32_t room,unsigned tick,FILE *log) {
    const MessiahWorldActor *body=play_model_player(model);
    if (!body || body->actor.runtime_id!=1439 || body->scene!=room ||
        play_model_controlled_script_room(model)!=room) return -1;
    int health=body->actor.core.health;
    /* Scene2RadiationArea requests 15. Fresh player mode 1 scales damage by 75 percent. */
    if (exposure->ticks && exposure->health-health!=11) return -1;
    if (log && (exposure->ticks==1 || exposure->ticks%30==0))
        fprintf(log,"S1R13 exposure tick=%u health=%d hits=%u requests=%u starts=%u\n",
            tick,health,exposure->ticks,pass->sound.requests,pass->sound.starts);
    ++exposure->ticks;
    exposure->health=health;
    return 0;
}

static inline int cargo_exposure_complete(const CargoExposure *exposure,const CargoRadiationPass *pass) {
    return pass->entries==1 && exposure->ticks>=21 && exposure->health>0 &&
           pass->sound.requests==2 && pass->sound.starts==1;
}

static inline int cargo_radiation_entered(const CargoRadiationPass *pass) {
    return pass->entries==1 && !pass->exits && !pass->armed &&
           pass->sound.requests==1 && pass->sound.starts==1;
}

static inline int cargo_radiation_complete(const CargoRadiationPass *pass) {
    return pass->entries==2 && pass->exits==2 && pass->armed &&
           pass->sound.requests==2 && pass->sound.starts==2;
}
#endif
