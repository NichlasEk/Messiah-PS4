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
