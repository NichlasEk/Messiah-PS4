#include "messiah_ai.h"
#include <string.h>
static void put32(uint8_t *p,uint32_t n) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(8*i));
}
int messiah_ai_init(const void *header,size_t size,uint32_t serial,MessiahAIState *out) {
    const uint8_t *h=header;
    if (!h || size<542 || !out) return -1;
    if (!(h[8]&0x18)) return 1;
    MessiahAIState next={0};
    put32(next.record,serial);
    put32(next.record+4,14);put32(next.record+8,14);
    memcpy(next.record+0xac,h+0xfc,2);
    memcpy(next.record+0xae,h+0x11a,2);
    next.record[0xb1]=h[0xfe];
    next.record[0xb4]=h[0x100];next.record[0xb6]=h[0x102];
    /* The source fields above are words, not byte-sized settings. */
    next.record[0xb5]=h[0x101];next.record[0xb7]=h[0x103];
    memcpy(next.record+0x160,h+0x104,4);
    for (unsigned i=0;i<4;++i) memcpy(next.record+0x168+4*i,h+0x108+4*i,4);
    int32_t signed_byte=h[0xff]<128?h[0xff]:(int32_t)h[0xff]-256;
    put32(next.record+0x98,(uint32_t)signed_byte);
    put32(next.record+0x9c,(uint32_t)h[0x1a]*100);
    put32(next.record+0xa0,(uint32_t)h[0x1b]*100);
    next.record[0x178]=1;
    next.valid=1;*out=next;return 0;
}

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int32_t signed32(uint32_t n) {
    return (int32_t)(n<UINT32_C(0x80000000)?(int64_t)n:(int64_t)n-INT64_C(4294967296));
}
static int divide(uint32_t value,uint32_t divisor,int32_t *out) {
    int32_t a=signed32(value),b=signed32(divisor);
    if (!b || (a==INT32_MIN && b==-1)) return -1;
    *out=a/b;return 0;
}
static int visit(const MessiahAIWorldActor *world,size_t count,size_t index,
    size_t *budget,const MessiahAIWorldActor **actor) {
    if (index>=count) return -1;
    if (!*budget) return -2;
    --*budget;*actor=world+index;
    if ((*actor)->ai && !(*actor)->ai->valid) return -1;
    return 0;
}
static int strength(const MessiahAIWorldActor *world,size_t count,size_t index,
    float distance,size_t *budget,int32_t *out) {
    const MessiahAIWorldActor *actor;int status=visit(world,count,index,budget,&actor);
    if (status) return status;
    if (!actor->ai) {*out=0;return 0;}
    uint32_t own=get32(actor->ai->record+0x98),sum=0,n=1;
    for (index=actor->attached_next;index!=SIZE_MAX;index=actor->attached_next) {
        status=visit(world,count,index,budget,&actor);if (status) return status;
        const uint8_t *r=actor->ai?actor->ai->record:NULL;
        if (r && (long double)signed32(get32(r+0x9c))<distance &&
            (long double)signed32(get32(r+0xa0))>distance && get32(r+0x98)) {
            sum+=get32(r+0x98);++n;
        }
        if (actor->type&16) {
            if (!r) return -1; /* Original dereferences a missing AI here. */
            if (!get32(r+0x98) && n==1) ++n;
        }
    }
    return divide(n!=1 && !sum?0:own+sum,n,out);
}
int messiah_ai_group_statistics(const MessiahAIWorldActor *world,size_t count,
    size_t leader,size_t budget,MessiahAIGroupStats *out) {
    if (!world || !out || leader>=count || !world[leader].ai || !world[leader].ai->valid) return -1;
    const MessiahAIState *ai=world[leader].ai;
    uint32_t distance_bits=get32(ai->group+0x18);float distance;
    memcpy(&distance,&distance_bits,4);
    if (!(distance<=3.4028234663852886e38f && distance>=-3.4028234663852886e38f)) return -1;
    uint32_t health=0,power=0,divisor=get32(ai->group)+1;
    MessiahAIGroupStats next;
    for (size_t i=leader;i!=SIZE_MAX;i=world[i].group_next) {
        const MessiahAIWorldActor *actor;int32_t value;
        int status=visit(world,count,i,&budget,&actor);if (status) return status;
        if (!actor->ai) return -1;
        health+=get32(actor->ai->record+0xa8);
        status=strength(world,count,i,distance,&budget,&value);if (status) return status;
        power+=(uint32_t)value;
    }
    if (divide(health,divisor,&next.health) || divide(power,divisor,&next.strength)) return -1;
    uint32_t own_class=get32(ai->record+0x160)&UINT32_C(0xffff9fff),allies=0,enemies=0;
    for (size_t i=0;i<count;++i) {
        const MessiahAIWorldActor *actor;int status=visit(world,count,i,&budget,&actor);
        if (status) return status;
        if (!actor->ai) return -1; /* Original AI world list requires AI. */
        const uint8_t *r=actor->ai->record;
        if (!get32(r+0x98) || !(actor->flags&0x100)) continue;
        if ((get32(r+0x160)&UINT32_C(0xffff9fff))&own_class) ++allies;
        else if (!(get32(r+0x168)&own_class)) ++enemies;
    }
    next.balance=10000;
    if (enemies && divide(allies*100,enemies,&next.balance)) return -1;
    *out=next;return 0;
}
