#include "messiah_animation.h"
#include <string.h>
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1]<<8); }
static uint32_t u32(const uint8_t *p) { return u16(p) | (uint32_t)u16(p+2)<<16; }
static float signed16(const uint8_t *p) {
    uint32_t n=u16(p); return (float)(n<32768 ? (int32_t)n : (int32_t)n-65536);
}
int messiah_animation_archive_open(MessiahAnimationArchive *out, const void *idx,
                                    size_t is, const void *data, size_t ds) {
    const uint8_t *p=idx;
    if (!out || !idx || !data || is%128) return -1;
    for (size_t n=0;n<is;n+=128) {
        size_t off=u32(p+n+120), len=u32(p+n+124);
        if (!memchr(p+n,0,120) || off>ds || len>ds-off) return -1;
    }
    *out=(MessiahAnimationArchive){idx,data,is,ds}; return 0;
}
int messiah_animation_open(MessiahAnimation *out, const void *data, size_t size) {
    const uint8_t *p=data;
    if (!out || !p || size<12) return -1;
    uint16_t tracks=u16(p+2), samples=u16(p+8);
    if ((size-12)/12<tracks) return -1;
    for (size_t n=0;n<tracks;++n) {
        size_t off=u32(p+12+n*12+8);
        if (off>size || (size-off)/8<samples) return -1;
    }
    *out=(MessiahAnimation){p,size,u16(p),tracks,samples,u32(p+4)}; return 0;
}
int messiah_animation_find(const MessiahAnimationArchive *a, const char *name, MessiahAnimation *out) {
    if (!a || !name || !out || !a->index || !a->data || a->index_size%128) return -1;
    size_t len=strlen(name);
    if (len>=120) return -1;
    for (size_t n=0;n<a->index_size;n+=128) {
        const uint8_t *p=a->index+n;
        if (!memcmp(p,name,len) && p[len]==0) {
            size_t off=u32(p+120), size=u32(p+124);
            if (off>a->data_size || size>a->data_size-off) return -1;
            return messiah_animation_open(out,a->data+off,size);
        }
    }
    return -1;
}
static const uint8_t *track(const MessiahAnimation *a, uint32_t n) {
    if (!a || !a->data || n>=a->track_count || a->size<12 || n>=(a->size-12)/12) return NULL;
    return a->data+12+(size_t)n*12;
}
int messiah_animation_track(const MessiahAnimation *a, uint32_t n, MessiahAnimationTrack *out) {
    const uint8_t *p=track(a,n);
    if (!p || !out) return -1;
    MessiahAnimationTrack v; v.id=u16(p);
    for (unsigned i=0;i<3;++i) v.values[i]=signed16(p+2+i*2)*0.1f;
    *out=v; return 0;
}
int messiah_animation_sample(const MessiahAnimation *a, uint32_t n, uint32_t s, float out[4]) {
    const uint8_t *p=track(a,n);
    if (!p || !out || s>=a->sample_count) return -1;
    size_t off=u32(p+8);
    if (off>a->size || (a->size-off)/8<=s) return -1;
    p=a->data+off+(size_t)s*8;
    for (unsigned i=0;i<4;++i) out[i]=signed16(p+i*2)*0x1p-14f;
    return 0;
}
