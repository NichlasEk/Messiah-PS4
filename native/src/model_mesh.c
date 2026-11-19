#include "messiah_model_mesh.h"
#include "messiah_topology.h"
#include <stdlib.h>
#include <string.h>
static uint16_t u16(const uint8_t *p) {return p[0]|(uint16_t)p[1]<<8;}
static uint32_t u32(const uint8_t *p) {return u16(p)|(uint32_t)u16(p+2)<<16;}
static void *allocate(size_t count,size_t unit,size_t *remaining) {
    if (!count) count=1;
    if (count>*remaining/unit) return NULL;
    void *p=calloc(count,unit);if (p) *remaining-=count*unit;return p;
}
void messiah_model_mesh_destroy(MessiahModelMesh *m) {
    if (m) {free(m->points);free(m->triangles);free(m);}
}
int messiah_model_mesh_create(const MessiahModel *model,const float *poses,
    size_t pose_count,int weighted,size_t budget,MessiahModelMesh **out) {
    const MessiahModelView *v=messiah_model_get(model);
    if (!v || !out || pose_count!=v->node_count || (pose_count && (!poses || !v->vertices))) return -1;
    size_t points=0,triangles=0,maxrow=0,maxjoin=0,maxseam=0;
    for (size_t g=0;g<v->spans.group_count;++g) {
        const MessiahDcrGroup *r=v->groups+g;size_t n=r->record_count;
        if (!n || n>32767 || points>UINT32_MAX-n-1) return -1;
        points+=n+(r->part_flags?0:1);if (n>maxrow) maxrow=n;
        if (r->part_flags) {
            /* Explicit tables index a single contiguous row in this path. */
            if (v->geometry[r->part_offset]!=1) return -1;
            triangles+=r->part_flags;
        } else {
            triangles+=2*n; /* Space for both optional end fans. */
            if (g && v->groups[g-1].part==r->part) {
                size_t join=v->groups[g-1].record_count+n+2;
                triangles+=join;if (join>maxjoin) maxjoin=join;
            }
        }
        if (triangles>UINT32_MAX) return -1;
    }
    for (size_t part=0;part<v->part_count;++part) {
        size_t off=u32(v->geometry+40+part*4),shared=u32(v->geometry+off+28);
        if (!shared) continue;
        if (shared>v->geometry_size || v->geometry_size-shared<8) return -1;
        size_t n=u16(v->geometry+shared+2),table=u32(v->geometry+shared+4);
        if (!n || table>v->geometry_size || n>(v->geometry_size-table)/8 ||
            points>UINT32_MAX-n-2 || triangles>UINT32_MAX-n) return -1;
        points+=n+2;triangles+=n;if (n>maxseam) maxseam=n;
    }
    MessiahModelMesh *m=allocate(1,sizeof *m,&budget);if (!m) return -1;
    size_t *bases=NULL;uint8_t *a=NULL,*b=NULL;MessiahPackedTriangle *joined=NULL;
    MessiahSeamVertex *seam_vertices=NULL;MessiahTriangle *seam_triangles=NULL;
    m->points=allocate(points,sizeof *m->points,&budget);
    m->triangles=allocate(triangles,sizeof *m->triangles,&budget);
    bases=allocate(v->spans.group_count,sizeof *bases,&budget);
    a=allocate(maxrow+1,10,&budget);b=allocate(maxrow+1,10,&budget);
    joined=allocate(maxjoin,sizeof *joined,&budget);
    seam_vertices=allocate(maxseam+2,sizeof *seam_vertices,&budget);
    seam_triangles=allocate(maxseam,sizeof *seam_triangles,&budget);
    if (!seam_vertices || !seam_triangles || !m->points || !m->triangles || !bases || !a || !b || !joined) goto fail;
    for (size_t g=0;g<v->spans.group_count;++g) {
        const MessiahDcrGroup *r=v->groups+g;size_t base=m->point_count,n=r->record_count;bases[g]=base;
        for (size_t i=0;i<n;++i) {
            size_t off=r->records_offset+i*10;
            MessiahSkinPoint *point=m->points+m->point_count;
            const uint8_t *record=v->geometry+off;
            if (pose_count) {
                if (messiah_skin_record(record,v->geometry_size-off,v->vertices,
                    v->spans.vertex_count,poses,pose_count,weighted,point)) goto fail;
            } else {
                /* Rigid DCR rows store signed local coordinates (PC 46dc60).
                 * Actor-specific origin and world matrix belong to the instance. */
                for (unsigned k=0;k<3;k++) point->position[k]=(int16_t)u16(record+2*k)*.1f;
                point->uv[0]=record[6];point->uv[1]=record[7];
            }
            ++m->point_count;
        }
        if (r->part_flags) {
            size_t off=u32(v->geometry+r->part_offset+24),count=r->part_flags;
            if (off>v->geometry_size || count>(v->geometry_size-off)/6) goto fail;
            for (size_t i=0;i<count;++i) {
                MessiahModelTriangle t={{0},(uint32_t)r->part};
                for (unsigned j=0;j<3;++j) {
                    uint16_t index=u16(v->geometry+off+i*6+j*2);
                    if (index>=n) goto fail;
                    t.index[j]=(uint32_t)(base+index);
                }
                m->triangles[m->triangle_count++]=t;
            }
            continue;
        }
        m->points[m->point_count]=m->points[base];
        m->points[m->point_count++].uv[0]=u16(v->geometry+r->group_offset+2);
        uint16_t flags=u16(v->geometry+r->part_offset+20);
        int first=!g || v->groups[g-1].part!=r->part;
        int last=g+1==v->spans.group_count || v->groups[g+1].part!=r->part;
        if ((first && (flags&1)) || (last && (flags&2))) {
            /* Each cap uses the original polygon fan, including closing point. */
            for (unsigned end=0;end<2;++end) {
                if (!(end?(last&&(flags&2)):(first&&(flags&1)))) continue;
                for (size_t i=1;i<n;++i) {
                    MessiahModelTriangle t={{(uint32_t)base,(uint32_t)(base+i),
                        (uint32_t)(base+i+1)},(uint32_t)r->part};
                    if (end) {uint32_t x=t.index[1];t.index[1]=t.index[2];t.index[2]=x;}
                    m->triangles[m->triangle_count++]=t;
                }
            }
        }
        if (!first) {
            const MessiahDcrGroup *prev=v->groups+g-1;size_t an=prev->record_count;
            size_t as=(an+1)*10,bs=(n+1)*10;
            if (as>v->geometry_size-prev->records_offset || bs>v->geometry_size-r->records_offset) goto fail;
            memcpy(a,v->geometry+prev->records_offset,as);memcpy(b,v->geometry+r->records_offset,bs);
            for (size_t i=0;i<an;++i) a[i*10+9]|=1;
            for (size_t i=0;i<n;++i) b[i*10+9]|=1;
            size_t written=0;
            if (messiah_topology_join(a,as,an,b,bs,n,(uint32_t)r->part,budget,joined,maxjoin,&written)) goto fail;
            for (size_t i=0;i<written;++i) {
                MessiahModelTriangle t={{0},(uint32_t)r->part};
                for (unsigned j=0;j<3;++j) {
                    unsigned ix=joined[i].index[j?3-j:0];
                    if (ix>=an+n+2) goto fail;
                    t.index[j]=(uint32_t)(bases[g-1]+ix);
                }
                m->triangles[m->triangle_count++]=t;
            }
        }
    }
    for (size_t part=0;part<v->part_count;++part) {
        size_t off=u32(v->geometry+40+part*4),shared=u32(v->geometry+off+28);
        if (!shared) continue;
        size_t n=u16(v->geometry+shared+2),table=u32(v->geometry+shared+4),nv=0,nt=0;
        uint16_t flags=u16(v->geometry+off+20);int override=-1;
        if (flags&0x80) override=(flags&0x100)?0:v->geometry[off]-1;
        if (messiah_topology_seam(v->geometry+table,v->geometry_size-table,n,
            (uint16_t)part,v->geometry[shared],seam_vertices,maxseam+2,
            seam_triangles,maxseam,&nv,&nt)) goto fail;
        size_t base=m->point_count;
        for (size_t i=0;i<nv;++i) {
            MessiahModelSeamReference ref;
            if (messiah_model_seam_reference(model,part,seam_vertices[i].entry,override,&ref)) goto fail;
            MessiahSkinPoint *point=m->points+m->point_count;
            if (messiah_skin_record(v->geometry+ref.record_offset,v->geometry_size-ref.record_offset,
                v->vertices,v->spans.vertex_count,poses,pose_count,weighted,point)) goto fail;
            if (ref.part!=part) {
                point->uv[0]=ref.u;point->uv[1]=ref.v;
                if (flags&0x80) {
                    MessiahModelSeamReference owner;
                    if (messiah_model_seam_reference(model,part,seam_vertices[i].owner_entry,-1,&owner)) goto fail;
                    point->uv[1]=v->geometry[owner.record_offset+7];
                }
            }
            if (seam_vertices[i].closing) point->uv[0]=v->geometry[shared+1];
            ++m->point_count;
        }
        for (size_t i=0;i<nt;++i) {
            MessiahModelTriangle t={{0},(uint32_t)part};
            for (unsigned j=0;j<3;++j) t.index[j]=(uint32_t)(base+seam_triangles[i].index[j]);
            m->triangles[m->triangle_count++]=t;
        }
    }
    free(bases);free(a);free(b);free(joined);free(seam_vertices);free(seam_triangles);*out=m;return 0;
fail:
    free(bases);free(a);free(b);free(joined);free(seam_vertices);free(seam_triangles);messiah_model_mesh_destroy(m);return -1;
}

int messiah_model_seam_reference(const MessiahModel *model,size_t owner,
    size_t entry,int override,MessiahModelSeamReference *out) {
    const MessiahModelView *v=messiah_model_get(model);
    if (!v || !out || owner>=v->part_count || override< -1 || override>UINT16_MAX) return -1;
    size_t part=u32(v->geometry+40+owner*4);
    if (part>v->geometry_size || v->geometry_size-part<36) return -1;
    size_t shared=u32(v->geometry+part+28);
    if (!shared || shared>v->geometry_size || v->geometry_size-shared<8 ||
        entry>=u16(v->geometry+shared+2)) return -1;
    size_t table=u32(v->geometry+shared+4);
    if (table>v->geometry_size || entry>=(v->geometry_size-table)/8) return -1;
    const uint8_t *p=v->geometry+table+entry*8;
    MessiahModelSeamReference next={u16(p),u16(p+2),u16(p+4),p[6],p[7],0};
    if (next.part>=v->part_count) return -1;
    if (next.part==owner && override>=0) next.group=(uint16_t)override;
    for (size_t g=0;g<v->spans.group_count;++g) {
        const MessiahDcrGroup *row=v->groups+g;
        if (row->part==next.part && row->group==next.group) {
            if (next.record>=row->record_count) return -1;
            next.record_offset=row->records_offset+(size_t)next.record*10;
            *out=next;return 0;
        }
    }
    return -1;
}
