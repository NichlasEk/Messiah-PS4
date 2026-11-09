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

static int span(const MessiahDcr *v,size_t offset,size_t count,size_t stride) {
    return offset<=v->size && count<=(v->size-offset)/stride;
}
static int valid_view(const MessiahDcr *view) {
    MessiahDcr checked;
    return view && !messiah_dcr_open(view->data,view->size,&checked) &&
        checked.node_count==view->node_count && checked.node_offset==view->node_offset;
}
static int part_header(const MessiahDcr *v,size_t i,int *swapped,size_t *offset) {
    size_t at=u32(v->data+40+i*4);
    if (!span(v,at,1,36) || !span(v,at+36,v->data[at],4)) return -1;
    if (v->data[at+1]>=3 && (!u16(v->data+at+2) || v->data[0]==1)) *swapped=1;
    *offset=at;return 0;
}
static int group_span(const MessiahDcr *v,size_t part,size_t at,size_t group,int swapped,
    MessiahDcrGroup *out) {
    if (group>=v->data[at]) return -1;
    size_t sub=u32(v->data+at+36+group*4);
    if (!span(v,sub,1,8)) return -1;
    size_t count=swapped?(size_t)v->data[sub]*256+v->data[at+1]:
        (size_t)v->data[at+1]*256+v->data[sub];
    size_t records=u32(v->data+sub+4);
    if (!span(v,records,count,10)) return -1;
    *out=(MessiahDcrGroup){part,group,at,sub,records,count,u16(v->data+at+2),(uint8_t)swapped};return 0;
}
int messiah_dcr_group(const MessiahDcr *view,size_t part,size_t group,
    size_t budget,MessiahDcrGroup *out) {
    if (!out || !valid_view(view) || part>=view->data[0] ||
        overlap(out,sizeof(*out),view->data,view->size) ||
        overlap(out,sizeof(*out),view,sizeof(*view))) return -1;
    int swapped=0;size_t at=0;
    for (size_t i=0;i<=part;++i) {
        if (!budget--) return -2;
        if (part_header(view,i,&swapped,&at)) return -1;
    }
    return group_span(view,part,at,group,swapped,out);
}
int messiah_dcr_geometry(const MessiahDcr *view,size_t budget,MessiahDcrGeometry *out) {
    if (!out || !valid_view(view) ||
        overlap(out,sizeof(*out),view->data,view->size) ||
        overlap(out,sizeof(*out),view,sizeof(*view))) return -1;
    MessiahDcrGeometry next={0};next.vertex_offset=u32(view->data+36);
    int swapped=0;size_t maximum=0;
    for (size_t i=0;i<view->data[0];++i) {
        if (!budget--) return -2;
        size_t at;
        if (part_header(view,i,&swapped,&at)) return -1;
        size_t shared=u32(view->data+at+28);
        if (shared && (!span(view,shared,1,8) || !span(view,shared+8,u16(view->data+shared+2),8))) return -1;
        for (size_t j=0;j<view->data[at];++j) {
            if (!budget--) return -2;
            MessiahDcrGroup group;
            if (group_span(view,i,at,j,swapped,&group)) return -1;
            ++next.group_count;
            if (group.record_count>SIZE_MAX-next.record_count) return -1;
            next.record_count+=group.record_count;
            if (!view->node_count) continue;
            for (size_t k=0;k<group.record_count;++k) {
                if (!budget--) return -2;
                const uint8_t *record=view->data+group.records_offset+k*10;
                for (unsigned c=0;c<3;++c) {
                    unsigned index=u16(record+c*2);
                    /* Original signed comparisons ignore all negative indices. */
                    if (index<32768 && index>maximum) maximum=index;
                }
            }
        }
    }
    next.vertex_count=view->node_count?maximum+1:0;
    if (!span(view,next.vertex_offset,next.vertex_count,16)) return -1;
    *out=next;return 0;
}
