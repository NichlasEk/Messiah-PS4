#include "messiah_topology.h"
int messiah_topology_rows(size_t count,MessiahTriangle *out,size_t capacity) {
    if (!count || count>UINT32_MAX/2 || !out || capacity/2<count) return -1;
    uint32_t n=(uint32_t)count;
    out[0]=(MessiahTriangle){{0,n,n-1}};
    out[1]=(MessiahTriangle){{n,2*n-1,n-1}};
    for (uint32_t i=0;i+1<n;++i) {
        out[2+i*2]=(MessiahTriangle){{i,i+1,n+i}};
        out[3+i*2]=(MessiahTriangle){{n+i,i+1,n+i+1}};
    }
    return 0;
}
static uint32_t index16(const unsigned char *p) {return p[0]|(uint32_t)p[1]<<8;}
int messiah_topology_indexed(const void *bytes,size_t size,size_t count,
    size_t vertex_count,MessiahTriangle *out,size_t capacity) {
    if (count>capacity || count>size/6 || (count && (!bytes || !out))) return -1;
    const unsigned char *p=bytes;
    for (size_t i=0;i<count;++i) for (unsigned j=0;j<3;++j)
        if (index16(p+i*6+j*2)>=vertex_count) return -1;
    for (size_t i=0;i<count;++i) for (unsigned j=0;j<3;++j)
        out[i].index[j]=index16(p+i*6+j*2);
    return 0;
}

int messiah_topology_next_row(uint32_t current,uint32_t step,uint32_t end,
    uint32_t instance_flags,uint8_t *row_flags,size_t count,uint32_t *out) {
    if (!out || !step || current>INT32_MAX || end>INT32_MAX || step>INT32_MAX-current ||
        (count && !row_flags)) return -1;
    uint32_t next=current+step;
    if (!(instance_flags&0x100)) {
        uint32_t first=(current>>16)+1,last=next>>16,limit=end>>16;
        uint32_t stop=last<limit?last:limit;
        if (first<stop && stop>count) return -1;
        for (uint32_t row=first;row<stop;++row) {
            if (row_flags[row]&1) {next=row<<16;break;}
            row_flags[row]&=(uint8_t)~2u;
        }
    }
    *out=next;return 0;
}
