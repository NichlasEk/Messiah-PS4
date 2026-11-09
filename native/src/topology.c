#include "messiah_topology.h"
#include <stdlib.h>
#include <string.h>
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

static void finish_run(MessiahPackedTriangle *out,size_t start,size_t end,int quad) {
    uint16_t type=(quad && end-start!=1)?0xc000:0x4000;
    for (size_t i=start;i<end;++i) out[i].flags=(uint16_t)(type|((end-i)&0x3fff));
}
int messiah_topology_join(const void *previous,size_t previous_size,size_t na,
    const void *current,size_t current_size,size_t nb,uint32_t material,
    size_t limit,MessiahPackedTriangle *out,size_t capacity,size_t *written) {
    if (!previous || !current || !out || !written || !na || !nb || na>32767 || nb>32767 ||
        previous_size/10<=na || current_size/10<=nb) return -1;
    const unsigned char *a=previous,*b=current;
    size_t sa=0,sb=0;
    for (size_t i=0;i<na;++i) sa+=(index16(a+i*10+8)&0x100)!=0;
    for (size_t i=0;i<nb;++i) sb+=(index16(b+i*10+8)&0x100)!=0;
    if (!sa || !sb || sa+sb+2>65536) return -1;
    size_t max=na+nb+2;
    if (capacity<max || limit/sizeof(MessiahPackedTriangle)<max) return -1;
    MessiahPackedTriangle *tmp=malloc(max*sizeof *tmp);if (!tmp) return -1;
    size_t pa=0,pb=0,oa=0,ob=0,n=0,start=0;
    int ia=-1,ib=-1,last=-1,wrapa=0,wrapb=0,orientation=0;
    int direction=1,quad=1,runquad=1,result=-1;
    /* Each iteration advances at least one selected point; sparse rows wrap
     * once. Bound guards malformed state without changing caller output. */
    for (size_t work=0;work<4*(na+nb+2);++work) {
        if (wrapa && wrapb) {finish_run(tmp,start,n,runquad);result=0;break;}
        if (ia<0) {
            while (!(index16(a+pa*10+8)&0x100)) {if (++pa==na) {pa=0;wrapa=1;}}
            ia=(int)oa++;orientation=0;
        }
        if (ib<0) {
            while (!(index16(b+pb*10+8)&0x100)) {if (++pb==nb) {pb=0;wrapb=1;}}
            ib=(int)(sa+1+ob++);orientation=1;
        }
        if (last>=0) {
            if (quad!=runquad) {finish_run(tmp,start,n,runquad);start=n;runquad=quad;}
            if (n>=max) goto done;
            tmp[n++]=(MessiahPackedTriangle){{(uint16_t)(orientation?last:ib),
                (uint16_t)(orientation?ia:last),(uint16_t)(orientation?ib:ia)},0,material};
        }
        int takea=(a[pa*10+6]<b[pb*10+6] || wrapb) && !wrapa;
        int mark_a=(index16(a+pa*10+8)&0x60)!=0;
        int mark_b=!mark_a && (index16(b+pb*10+8)&0x60)!=0;
        if (mark_a && takea && (index16(b+(pb+1)*10+8)&0x60)) takea=0;
        else if (mark_b && !takea && (index16(a+(pa+1)*10+8)&0x60)) takea=1;
        if (takea) {
            if (direction!=2) quad=0;
            if (direction!=3) direction=1;
            last=ia;ia=-1;
            if (++pa==na) {
                if (wrapb) {
                    if (n>=max) goto done;
                    tmp[n++]=(MessiahPackedTriangle){{(uint16_t)ib,(uint16_t)last,(uint16_t)oa},0,material};
                } else {ia=(int)oa;orientation=!orientation;}
                pa=0;oa=0;wrapa=1;
            }
        } else {
            quad=direction==1;direction=2;last=ib;ib=-1;
            if (++pb==nb) {
                if (wrapa) {
                    if (n>=max) goto done;
                    tmp[n++]=(MessiahPackedTriangle){{(uint16_t)last,(uint16_t)ia,(uint16_t)(sa+1+ob)},0,material};
                } else {ib=(int)(sa+1+ob);orientation=!orientation;}
                pb=0;ob=0;wrapb=1;
            }
        }
    }
    if (!result) {memcpy(out,tmp,n*sizeof *tmp);*written=n;}
done:
    free(tmp);return result;
}

int messiah_topology_seam(const void *entries,size_t bytes,size_t count,
    uint16_t owner,uint16_t peer,MessiahSeamVertex *vertices,size_t vertex_capacity,
    MessiahTriangle *triangles,size_t triangle_capacity,size_t *vertex_count,size_t *triangle_count) {
    if (!entries || !count || count>UINT32_MAX-2 || count>bytes/8 || owner==peer ||
        !vertices || !triangles || !vertex_count || !triangle_count) return -1;
    const unsigned char *p=entries;size_t first[2]={count,count},number=0;
    for (size_t i=0;i<count;++i) {
        uint32_t part=index16(p+i*8);
        if (part==owner || part==peer) {
            unsigned side=part==peer;
            if (first[side]==count) first[side]=i;
            ++number;
        }
    }
    if (first[0]==count || first[1]==count || vertex_capacity<number+2 || triangle_capacity<number) return -1;
    /* No further failures: all scans have at least one matching entry. */
    size_t cursor[2]={first[0],first[1]},v=2,t=0;uint32_t id[2]={0,1},last=UINT32_MAX;
    int wrapped[2]={0,0};
    vertices[0]=(MessiahSeamVertex){(uint32_t)cursor[0],(uint32_t)cursor[0],0};
    vertices[1]=(MessiahSeamVertex){(uint32_t)cursor[1],(uint32_t)cursor[0],0};
    for (;;) {
        if (last!=UINT32_MAX) triangles[t++]=(MessiahTriangle){{id[0],id[1],last}};
        if (wrapped[0] && wrapped[1]) break;
        unsigned side=((cursor[0]<cursor[1] && !wrapped[0]) || wrapped[1])?0:1;
        last=id[side];uint16_t part=side?peer:owner;
        do {if (++cursor[side]==count) {cursor[side]=0;wrapped[side]=1;}}
        while (index16(p+cursor[side]*8)!=part);
        id[side]=(uint32_t)v;
        vertices[v++]=(MessiahSeamVertex){(uint32_t)cursor[side],(uint32_t)cursor[0],(uint8_t)wrapped[side]};
    }
    *vertex_count=v;*triangle_count=t;return 0;
}
