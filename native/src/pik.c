#include "messiah_pik.h"
#include <string.h>
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static int unpack(const uint8_t *data,size_t size,size_t at,size_t width,
    size_t height,uint8_t *pixels) {
    size_t written=0,total=width*height;
    for (size_t y=0;y<height;++y) {
        int64_t remaining=(int64_t)width;
        while (remaining!=0) {
            if (at>=size) return -1;
            unsigned control=data[at];
            /* Original42b860 does not consume zero, leaving later rows alone. */
            if (!control) return 0;
            ++at;
            size_t length=control<128?control:256-control;
            /* Original tests remaining!=0, allowing runs across a row.
             * Bound the total output rather than silently truncating a run. */
            if (length>total-written) return -1;
            size_t bytes=control<128?length:1;
            if (bytes>size-at) return -1;
            if (pixels) {
                if (control<128) memcpy(pixels+written,data+at,length);
                else memset(pixels+written,data[at],length);
            }
            at+=bytes;written+=length;remaining-=(int64_t)length;
        }
    }
    return 0;
}
int messiah_pik_frame(const uint8_t *data,size_t size,size_t frame,
    uint8_t *pixels,size_t capacity,MessiahPikInfo *info) {
    if (!data || size<16 || !pixels || !info) return -1;
    MessiahPikInfo next={u32(data),u32(data+4),u32(data+8)};
    if (!next.frames || !next.width || !next.height || next.width>INT32_MAX ||
        next.height>INT32_MAX || next.frames>(size-16)/2 || frame>=next.frames ||
        next.height>SIZE_MAX/next.width || (size_t)next.width*next.height>capacity) return -1;
    size_t table_end=16+(size_t)next.frames*2;
    unsigned raw=data[16+frame*2]|(unsigned)data[17+frame*2]<<8;
    int offset=raw<32768?(int)raw:(int)raw-65536;
    int64_t start=(int64_t)u32(data+12)+offset;
    if (start<(int64_t)table_end || (uint64_t)start>=size ||
        unpack(data,size,(size_t)start,next.width,next.height,NULL)) return -1;
    unpack(data,size,(size_t)start,next.width,next.height,pixels);
    *info=next;return 0;
}
int messiah_pik_palette_rgb(const uint8_t *palette,size_t palette_size,
    const uint8_t *indices,size_t count,uint8_t *rgb,size_t capacity) {
    if (!palette || palette_size!=512 || !indices || !rgb ||
        count>SIZE_MAX/3 || count*3>capacity) return -1;
    for (size_t i=0;i<count;++i) {
        const uint8_t *p=palette+(size_t)indices[i]*2;
        unsigned color=p[0]|(unsigned)p[1]<<8;
        /* Original426746: five-bit channels shifted, not bit-replicated. */
        rgb[i*3]=(uint8_t)((color&0x7c00)>>7);
        rgb[i*3+1]=(uint8_t)((color&0x3e0)>>2);
        rgb[i*3+2]=(uint8_t)((color&0x1f)<<3);
    }
    return 0;
}

/* Immutable decoded storage can be shared by many live particle instances. */
#include <stdlib.h>
struct MessiahPikImage {
    size_t references,frame_bytes;
    MessiahPikInfo info;
    uint8_t rgb[];
};
int messiah_pik_image_create(const uint8_t *data,size_t size,
    const uint8_t *palette,size_t palette_size,size_t budget,MessiahPikImage **out) {
    if (!data || size<16 || !palette || palette_size!=512 || !out) return -1;
    uint32_t frames=u32(data),width=u32(data+4),height=u32(data+8);
    if (!frames || !width || !height || width>INT32_MAX || height>INT32_MAX ||
        frames>(size-16)/2 || height>SIZE_MAX/width) return -1;
    size_t pixels=(size_t)width*height;
    if (pixels>SIZE_MAX/3 || frames>(SIZE_MAX-sizeof(MessiahPikImage))/(pixels*3)) return -2;
    size_t allocation=sizeof(MessiahPikImage)+(size_t)frames*pixels*3;
    if (allocation>budget || pixels>budget-allocation) return -2;
    MessiahPikImage *image=malloc(allocation);
    if (!image) return -3;
    uint8_t *indices=malloc(pixels);
    if (!indices) {free(image);return -3;}
    image->references=1;image->frame_bytes=pixels*3;
    for (uint32_t i=0;i<frames;++i) {
        memset(indices,0,pixels);
        if (messiah_pik_frame(data,size,i,indices,pixels,&image->info) ||
            messiah_pik_palette_rgb(palette,palette_size,indices,pixels,
                image->rgb+(size_t)i*image->frame_bytes,image->frame_bytes)) {
            free(indices);free(image);return -1;
        }
    }
    free(indices);*out=image;return 0;
}
int messiah_pik_image_retain(MessiahPikImage *image) {
    if (!image || image->references==SIZE_MAX) return -1;
    ++image->references;return 0;
}
void messiah_pik_image_release(MessiahPikImage *image) {
    if (image && !--image->references) free(image);
}
int messiah_pik_image_frame(const MessiahPikImage *image,size_t frame,
    MessiahPikFrameView *view) {
    if (!image || !view || frame>=image->info.frames) return -1;
    MessiahPikFrameView next={image->info,image->rgb+frame*image->frame_bytes,image->frame_bytes};
    *view=next;return 0;
}
