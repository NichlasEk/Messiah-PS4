#include "messiah_actor.h"
#include <math.h>
#include <string.h>
static uint16_t word(const uint8_t *p) { return (uint16_t)(p[0]|(unsigned)p[1]<<8); }
static int16_t signed_word(const uint8_t *p) {
    unsigned v=word(p);return (int16_t)(v<32768?(int)v:(int)v-65536);
}
static float real(const uint8_t *p) {
    uint32_t bits=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float v;memcpy(&v,&bits,4);return v;
}
int messiah_actor_core_from_header(const uint8_t *h,size_t size,MessiahActorCore *core) {
    if (!h || size<542 || !core) return -1;
    MessiahActorCore next=*core;
    next.flags|=0x100;next.header_flags=word(h+6);
    next.class_bits=(uint8_t)(next.header_flags&0x70);next.type=h[8];next.field213=h[30];
    next.body_radius=word(h+32);next.feet_radius=word(h+36);
    if (!next.feet_radius) next.feet_radius=next.body_radius;
    next.field1bc=signed_word(h+24);
    next.feet_offset=(float)signed_word(h+38);next.body_offset=(float)signed_word(h+34);
    if (next.type==0x20) next.scale=(float)((long double)h[9]*(long double)0.01);
    else {
        int value=h[9]<128?h[9]:(int)h[9]-256;
        next.scale=(float)((long double)value*(long double)0.009999999776482582f+1.0L);
    }
    next.gravity=real(h+40);next.terminal_velocity=real(h+44);
    if (!isfinite(next.gravity) || !isfinite(next.terminal_velocity)) return -1;
    next.field1c0=255;next.health=next.health_limit=signed_word(h+28);
    *core=next;return 0;
}
int messiah_actor_core_from_cmp(const uint8_t *data,size_t size,int32_t id,
    MessiahCmpActor *definition,MessiahActorCore *core) {
    MessiahCmpActor found;
    if (!definition || !core || messiah_cmp_find_actor(data,size,id,&found)) return -1;
    MessiahActorCore next=*core;
    if (messiah_actor_core_from_header(data+found.header_offset,size-found.header_offset,&next)) return -1;
    *definition=found;*core=next;return 0;
}
