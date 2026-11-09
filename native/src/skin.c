#include "messiah_skin.h"
#include <math.h>
static int ref16(const unsigned char *p) {
    unsigned n=p[0]|(unsigned)p[1]<<8;return n>=32768?(int)n-65536:(int)n;
}
int messiah_skin_record(const void *record,size_t size,
    const MessiahDcrVertex *vertices,size_t vertex_count,
    const float *poses,size_t pose_count,int weighted,MessiahSkinPoint *out) {
    if (!record || size<10 || !vertices || !poses || !out || pose_count>SIZE_MAX/12) return -1;
    const unsigned char *bytes=record;MessiahSkinPoint next={{0,0,0},{bytes[6],bytes[7]}};
    for (unsigned i=0;i<(weighted?3u:1u);++i) {
        int index=ref16(bytes+i*2);
        if (i && index==-1) continue;
        if (index<0 || (size_t)index>=vertex_count) return -1;
        const MessiahDcrVertex *v=vertices+index;
        if (v->node<0 || (size_t)v->node>=pose_count || (weighted && !isfinite(v->weight))) return -1;
        const float *m=poses+(size_t)v->node*12;
        for (unsigned j=0;j<3;++j) if (!isfinite(v->position[j])) return -1;
        for (unsigned j=0;j<12;++j) if (!isfinite(m[j])) return -1;
        for (unsigned j=0;j<3;++j) {
            long double value=(long double)v->position[2]*m[6+j];
            value+=(long double)v->position[1]*m[3+j];
            value+=(long double)v->position[0]*m[j];value+=m[9+j];
            if (weighted) {value*=v->weight;value+=next.position[j];}
            next.position[j]=(float)value;
            if (!isfinite(next.position[j])) return -1;
        }
    }
    *out=next;return 0;
}
