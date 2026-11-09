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
static float real(const uint8_t *p) {
    uint32_t bits=u32(p);float value;memcpy(&value,&bits,4);return value;
}
int messiah_particle_init_size(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    if (record[0x1dd]) {
        for (unsigned i=0;i<2;++i) {
            uint32_t draw=messiah_animation_random_next(random);
            long double source=real(record+0x1d4+i*4);
            long double amplitude=0x1.5558000555600p-16*source;
            long double baseline=source*0x1.555556p-2;
            putfloat(record+0x140+i*4,(float)(draw*amplitude+baseline));
        }
    }
    unsigned mode=record[0xd7];
    if (mode==1 || mode==2) {
        unsigned raw=record[0x15c]|(unsigned)record[0x15d]<<8;
        int life=raw<32768?(int)raw:(int)raw-65536;
        long double reciprocal=1.0L/life;
        for (unsigned i=0;i<2;++i) {
            long double value=real(record+0x140+i*4);
            if (mode==2) {
                value-=record[0xf8+i];
                putfloat(record+0x140+i*4,(float)record[0xf8+i]);
                putfloat(record+0xd8+i*4,(float)(-(value*reciprocal)));
            } else putfloat(record+0xd8+i*4,(float)(value*reciprocal));
        }
    }
    if (record[0xce]) {
        for (unsigned i=0;i<3;++i) {
            float old=real(record+0x54+i*4);
            float value=(float)((long double)real(record+0x140)*real(record+0x78+i*4)+old);
            putfloat(record+0x1b0+i*4,old);putfloat(record+0x1bc+i*4,old);
            putfloat(record+0x54+i*4,value);putfloat(record+0x60+i*4,value);
        }
    }
    return 0;
}
int messiah_particle_init_spread(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    float delta[6]={0};
    for (unsigned i=0;i<6;++i) {
        long double source=real(record+0x84+i*4);
        /* Original fcomp/je skips zero and unordered (NaN) amplitudes. */
        if (source==0 || source!=source) continue;
        uint32_t draw=messiah_animation_random_next(random);
        unsigned mode=record[0xb4+i];
        if (i<3) {
            long double product=(source*0x1.0002p-15);
            if (mode>1) product*=2;
            product*=draw;
            if (mode==0) delta[i]=(float)(0.0L+product);
            else if (mode==1) delta[i]=(float)(0.0L-product);
            else delta[i]=(float)((product-source)+0.0L);
        } else if (mode<2) {
            long double product=(0x1.5558000555600p-16*source)*draw;
            long double baseline=source*0x1.555556p-2;
            long double sum=product+baseline;
            delta[i]=(float)(mode==0?sum+0.0L:0.0L-sum);
        } else {
            long double product=(0x1.5558000555600p-15*source)*draw;
            long double deviation=product-0x1.5555555555555p-1*source;
            float rounded=(float)(deviation+0.0L);
            long double gap=source*0x1.555556p-2;
            delta[i]=(float)(deviation>=0?(long double)rounded+gap:(long double)rounded-gap);
        }
    }
    for (unsigned i=0;i<6;++i) {
        unsigned offset=i<3?0x54+i*4:0x78+(i-3)*4;
        putfloat(record+offset,(float)((long double)real(record+offset)+delta[i]));
    }
    return 0;
}
static unsigned word(const uint8_t *p) { return p[0]|(unsigned)p[1]<<8; }
static void putword(uint8_t *p,unsigned n) { p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8); }
int messiah_particle_init_angles(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    memcpy(record+0x60,record+0x54,12);memcpy(record+4,record+0x54,12);record[0xd5]=1;
    if (!word(record+0x164) && !word(record+0x16e) && !word(record+0x178)) return 0;
    for (unsigned i=0;i<3;++i) {
        unsigned base=0x15e + i*10;
        if (word(record+base+8)) {
            /* Original perturbs second signed word before first. */
            for (unsigned j=0;j<2;++j) {
                unsigned offset=base+4-j*2,raw=word(record+offset);
                int value=raw<32768?(int)raw:(int)raw-65536;
                uint32_t draw=messiah_animation_random_next(random);
                double result=(double)((long double)draw*0x1.0002p-15*(value/2)+value);
                putword(record+offset,(uint32_t)(int32_t)result);
            }
        }
    }
    for (unsigned i=0;i<3;++i) {
        unsigned base=0x15e + i*10,result=0;
        /* Original uses166 for ALL axes, including Y/Z. */
        if (word(record+base+6) && word(record+0x166)) {
            uint32_t draw=messiah_animation_random_next(random);
            double value=(double)((long double)draw*0x1.ffe4p-4);
            result=(uint32_t)value;
        }
        putword(record+base,result);
    }
    memset(record+0xe0,0,12);return 0;
}
int messiah_particle_init_numeric(uint8_t *record,size_t size,uint32_t image_frames,
    MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    uint8_t next[516];memcpy(next,record,516);MessiahAnimationRandom rng=*random;
    if (messiah_particle_init_spread(next,516,&rng) ||
        messiah_particle_init_angles(next,516,&rng) ||
        messiah_particle_init_size(next,516,&rng) ||
        messiah_particle_init_tail(next,516,image_frames,&rng)) return -1;
    memcpy(record,next,516);*random=rng;return 0;
}
