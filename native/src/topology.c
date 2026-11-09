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
