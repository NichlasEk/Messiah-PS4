#include "messiah_dcr.h"
#include <math.h>
#include <string.h>
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static float real(const uint8_t *p) {uint32_t bits=u32(p);float value;memcpy(&value,&bits,4);return value;}
static void put(uint8_t *p,float value) {
    uint32_t bits;memcpy(&bits,&value,4);
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(bits>>(i*8));
}
static int overlap(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}
int messiah_dcr_open(const void *data,size_t size,MessiahDcr *out) {
    const uint8_t *p=data;
    if (!p || !out || size<40 || (size_t)p[0]>(size-40)/4) return -1;
    size_t offset=u32(p+32);uint16_t count=u16(p+28);
    if (offset>size || count>(size-offset)/140 || (count && offset<40+(size_t)p[0]*4)) return -1;
    *out=(MessiahDcr){p,size,offset,count};return 0;
}
static int node_prepare(const uint8_t *source,float scale,MessiahDcrNode *out) {
    MessiahDcrNode next;memcpy(next.record,source,140);
    for (unsigned offset=0;offset<=108;offset+=4) {
        if (offset==12) continue;
        float value=real(source+offset);
        if (!isfinite(value)) return -1;
        value=(float)((long double)value*scale);
        if (!isfinite(value)) return -1;
        put(next.record+offset,value);
    }
    float square=real(source+136);
    if (!isfinite(square) || square<0) return -1;
    float radius=(float)(sqrtl((long double)square)*scale);
    if (!isfinite(radius)) return -1;
    put(next.record+136,radius);
    *out=next;return 0;
}
int messiah_dcr_prepare(const MessiahDcr *view,float scale,MessiahDcrNode *nodes,
    size_t capacity,float *header_value) {
    MessiahDcr checked;
    if (!view || !header_value || !isfinite(scale) ||
        messiah_dcr_open(view->data,view->size,&checked) ||
        checked.node_offset!=view->node_offset || checked.node_count!=view->node_count) return -1;
    if (capacity<view->node_count) return -2;
    size_t bytes=(size_t)view->node_count*sizeof(*nodes);
    if ((bytes && !nodes) || overlap(nodes,bytes,view->data,view->size) ||
        overlap(header_value,sizeof(*header_value),view->data,view->size) ||
        overlap(nodes,bytes,header_value,sizeof(*header_value)) ||
        overlap(nodes,bytes,view,sizeof(*view)) ||
        overlap(header_value,sizeof(*header_value),view,sizeof(*view))) return -1;
    float value=real(view->data+8);
    if (!isfinite(value)) return -1;
    value=(float)(10.0L*scale*value);
    if (!isfinite(value)) return -1;
    MessiahDcrNode staged;
    for (size_t i=0;i<view->node_count;++i)
        if (node_prepare(view->data+view->node_offset+i*140,scale,&staged)) return -1;
    for (size_t i=0;i<view->node_count;++i) {
        /* Inputs have been validated and cannot alias output. */
        node_prepare(view->data+view->node_offset+i*140,scale,&staged);
        nodes[i]=staged;
    }
    *header_value=value;return 0;
}
