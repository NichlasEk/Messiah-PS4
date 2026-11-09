#include "messiah_pik.h"
#include <assert.h>
#include <string.h>
static void put32(uint8_t *p,uint32_t n) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(i*8));
}
int main(void) {
    uint8_t data[28]={1,0,0,0,4,0,0,0,2,0,0,0,18};
    memcpy(data+18,(uint8_t[]){2,7,8,254,9,252,3},7);
    uint8_t pixels[8];memset(pixels,0xa5,sizeof pixels);MessiahPikInfo info={0};
    assert(!messiah_pik_frame(data,25,0,pixels,8,&info));
    assert(info.frames==1 && info.width==4 && info.height==2);
    assert(!memcmp(pixels,(uint8_t[]){7,8,9,9,3,3,3,3},8));
    for (size_t size=0;size<25;++size) {
        uint8_t before[8];memcpy(before,pixels,8);MessiahPikInfo old=info;
        assert(messiah_pik_frame(data,size,0,pixels,8,&info)==-1);
        assert(!memcmp(before,pixels,8) && !memcmp(&old,&info,sizeof info));
    }
    data[21]=0;memset(pixels,0xa5,8);
    assert(!messiah_pik_frame(data,22,0,pixels,8,&info));
    assert(!memcmp(pixels,(uint8_t[]){7,8,165,165,165,165,165,165},8));
    /* Runs can cross logical row boundaries; preserve original until zero. */
    data[18]=250;data[19]=11;data[20]=0;memset(pixels,0xa5,8);
    assert(!messiah_pik_frame(data,21,0,pixels,8,&info));
    assert(!memcmp(pixels,(uint8_t[]){11,11,11,11,11,11,165,165},8));
    uint8_t before[8];memcpy(before,pixels,8);MessiahPikInfo old=info;
    data[18]=247;
    assert(messiah_pik_frame(data,21,0,pixels,8,&info)==-1);
    assert(!memcmp(before,pixels,8) && !memcmp(&old,&info,sizeof info));
    assert(messiah_pik_frame(data,21,1,pixels,8,&info)==-1);
    assert(messiah_pik_frame(data,21,0,pixels,7,&info)==-1);
    put32(data,UINT32_MAX);
    assert(messiah_pik_frame(data,21,0,pixels,8,&info)==-1);
    put32(data,1);put32(data+4,UINT32_MAX);
    assert(messiah_pik_frame(data,21,0,pixels,8,&info)==-1);
    put32(data+4,4);data[16]=255;data[17]=255;
    assert(messiah_pik_frame(data,21,0,pixels,8,&info)==-1);
    uint8_t palette[512]={0},indices[4]={0,1,2,255},rgb[12];
    palette[2]=255;palette[3]=127;palette[4]=0;palette[5]=128;
    palette[510]=31;palette[511]=124;
    assert(!messiah_pik_palette_rgb(palette,512,indices,4,rgb,12));
    assert(!memcmp(rgb,(uint8_t[]){0,0,0,248,248,248,0,0,0,248,0,248},12));
    uint8_t saved[12];memcpy(saved,rgb,12);
    assert(messiah_pik_palette_rgb(palette,511,indices,4,rgb,12)==-1);
    assert(messiah_pik_palette_rgb(palette,512,indices,4,rgb,11)==-1);
    assert(messiah_pik_palette_rgb(palette,512,indices,SIZE_MAX,rgb,12)==-1);
    assert(!memcmp(rgb,saved,12));
    return 0;
}
