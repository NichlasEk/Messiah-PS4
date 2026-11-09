#include "messiah_particle.h"
#include <string.h>
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void put32(uint8_t *p,uint32_t n) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(i*8));
}
static void putfloat(uint8_t *p,float value) {
    uint32_t bits;memcpy(&bits,&value,4);put32(p,bits);
}
int messiah_particle_init_tail(uint8_t *record,size_t size,
    uint32_t image_frames,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    int random_frame=record[0x148] && !record[0x149];
    if (random_frame && (!image_frames || image_frames>INT32_MAX)) return -1;
    record[0xf0]=0;
    uint32_t draw=messiah_animation_random_next(random);
    putfloat(record+0xec,(float)((long double)draw*0x1.47b0a3dc29000p-21));
    record[0x151]=record[0xcf]=record[0xbb]=0;
    put32(record+0xc4,0);
    if (random_frame) {
        draw=messiah_animation_random_next(random);
        putfloat(record+0xc4,(float)((long double)draw*0x1.0002000000000p-15*(image_frames-1)));
    }
    for (unsigned i=0;i<3;++i) put32(record+0x108+i*4,u32(record+0x108+i*4)&0xfff);
    putfloat(record+0xc0,1);
    record[0x18f]=(u32(record+0x114)||u32(record+0x118)||u32(record+0x11c))?1:0;
    return 0;
}
