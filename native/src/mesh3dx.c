#include "messiah_3dx.h"
#include "messiah_light.h"
#include <math.h>
#include <string.h>

typedef char FloatMustHaveFourBytes[sizeof(float) == 4 ? 1 : -1];
static uint16_t u16(const uint8_t *p) { return (uint16_t)(p[0] | (unsigned)p[1] << 8); }
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static int32_t s16(const uint8_t *p) { unsigned n=u16(p); return n<32768 ? (int32_t)n : (int32_t)n-65536; }
static float f32(const uint8_t *p) { uint32_t n=u32(p); float f; memcpy(&f,&n,4); return f; }
static int take(size_t *cursor, size_t size, size_t count, size_t stride, size_t *start) {
    if (*cursor>size || (stride && count>(size-*cursor)/stride)) return -1;
    if (start) *start=*cursor;
    *cursor+=count*stride;
    return 0;
}
#define TAKE(n,s,p) do { if(take(&cursor,size,(n),(s),(p))) return -1; } while(0)

int messiah_3dx_open(Messiah3dx *out, const void *input, size_t size,
                    MessiahMesh *meshes, size_t mesh_capacity,
                    MessiahTexture *textures, size_t texture_capacity) {
    const uint8_t *data=input;
    Messiah3dx v;
    size_t cursor=128, groups, objects, descriptors, triggers;
    uint64_t totals[3]={0,0,0};
    if (!out) return -1;
    memset(out,0,sizeof(*out));
    if (!data || size<128) return -1;
    memset(&v,0,sizeof(v));
    v.data=data; v.size=size; v.meshes=meshes; v.textures=textures;
    v.mesh_count=u16(data+2); v.texture_count=u16(data+16);
    if (v.mesh_count>mesh_capacity || v.texture_count>texture_capacity ||
        (v.mesh_count && !meshes) || (v.texture_count && !textures)) return -1;
    TAKE(u16(data+22),152,NULL);
    TAKE(u16(data+36),16,&groups);
    for (unsigned i=0;i<u16(data+36);++i) {
        size_t group=groups+i*16, records;
        unsigned count=u16(data+group);
        TAKE(count,28,&records);
        for (unsigned j=0;j<count;++j) {
            TAKE(data[records+j*28+18],4,NULL);
            if (u16(data+group+8)&1) TAKE(1,280,NULL);
        }
    }
    if (u32(data+84)) {
        size_t grid, cells=1;
        TAKE(1,32,&grid);
        /* Check each factor before multiplication, including malicious grids. */
        for (unsigned j=0;j<3;++j) {
            uint32_t n=u32(data+grid+16+j*4);
            if (n && cells>SIZE_MAX/n) return -1;
            cells*=n;
        }
        TAKE(cells,4,NULL);
    }
    TAKE(v.mesh_count,248,&objects);
    for (uint32_t i=0;i<v.mesh_count;++i) {
        MessiahMesh *m=&meshes[i]; size_t obj=objects+(size_t)i*248, header;
        memset(m,0,sizeof(*m)); memcpy(m->name,data+obj,16);
        m->object_offset=obj;
        if (u32(data+obj+216)) return -1;
        for (unsigned j=0;j<3;++j) {
            m->position[j]=f32(data+obj+16+j*4);
            if (!isfinite(m->position[j])) return -1;
        }
        for (unsigned j=0;j<9;++j) {
            m->matrix[j]=f32(data+obj+48+j*4);
            if (!isfinite(m->matrix[j])) return -1;
        }
        TAKE(1,40,&header);
        m->vertices=u32(data+header); m->triangles=u32(data+header+4); m->quads=u32(data+header+8);
        totals[0]+=m->vertices; totals[1]+=m->triangles; totals[2]+=m->quads;
    }
    for (uint32_t i=0;i<v.mesh_count;++i) {
        MessiahMesh *m=&meshes[i];
        TAKE(m->vertices,12,&m->vertex_offset);
        for (uint32_t j=0;j<m->vertices;++j)
            for (unsigned k=0;k<3;++k)
                if (!isfinite(f32(data+m->vertex_offset+(size_t)j*12+k*4))) return -1;
    }
    for (unsigned quad=0;quad<2;++quad) {
        unsigned stride=quad?68:55, corners=quad?4:3, uv=quad?20:15, material=quad?52:39;
        for (uint32_t i=0;i<v.mesh_count;++i) {
            MessiahMesh *m=&meshes[i]; size_t start;
            uint32_t count=quad?m->quads:m->triangles;
            TAKE(count,stride,&start);
            if (quad) m->quad_offset=start; else m->triangle_offset=start;
            for (uint32_t j=0;j<count;++j) {
                const uint8_t *p=data+start+(size_t)j*stride;
                for (unsigned k=0;k<corners;++k) if(u16(p+k*2)>=m->vertices) return -1;
                for (unsigned k=0;k<corners*2;++k) if(!isfinite(f32(p+uv+k*4))) return -1;
                int32_t mat=s16(p+material);
                if(mat<0 || (uint32_t)mat>=v.texture_count) return -1;
            }
        }
    }
    for (unsigned i=0;i<3;++i) if(totals[i]!=u32(data+4+i*4)) return -1;
    v.geometry_end=cursor;
    TAKE(u32(data+40),1,NULL); TAKE(u32(data+44),1,NULL);
    TAKE(u16(data+20),68,&triggers);
    for(unsigned i=0;i<u16(data+20);++i) {
        const uint8_t *p=data+triggers+i*68; unsigned flags=u16(p+42);
        if ((flags&0x40)||(flags&0x2000)||!(flags&0x2bf)) continue;
        if ((flags&0x20)&&u32(p+36)) TAKE(1,152,NULL);
        if ((flags&0x200)&&u32(p+60)) TAKE(u32(p+60),1,NULL);
    }
    TAKE(u16(data+24),64,NULL); TAKE(u16(data+26),16,NULL);
    if(u16(data+28)) { TAKE(u16(data+28),80,NULL); TAKE(u16(data+30),48,NULL); }
    if(u32(data+104)) TAKE(1,16,NULL);
    TAKE(v.texture_count,56,&descriptors);
    for(uint32_t i=0;i<v.texture_count;++i) {
        MessiahTexture *t=&textures[i]; const uint8_t *p=data+descriptors+(size_t)i*56;
        memset(t,0,sizeof(*t)); memcpy(t->name,p,20);
        t->width=u16(p+20); t->height=u16(p+22); t->bits=u16(p+24);
        t->properties=u16(p+30);
        t->palette=s16(p+34); t->kind=p[54];
        t->external=t->kind==1||t->kind==17||t->kind==21||t->kind==25;
        if(t->external) { t->external_size=u32(p+48); TAKE(t->external_size,1,&t->external_offset); }
    }
    v.palette_count=(uint32_t)u16(data+18)+u16(data+32);
    TAKE(v.palette_count,8,NULL); TAKE(v.palette_count,768,&v.palette_offset);
    size_t pixels, pixel_end;
    TAKE(u32(data+48),1,&pixels); pixel_end=cursor;
    for(uint32_t i=0;i<v.texture_count;++i) {
        MessiahTexture *t=&textures[i];
        if(t->external) continue;
        if(t->bits!=4&&t->bits!=8&&t->bits!=16) return -1;
        uint64_t bytes=(uint64_t)t->width*t->height*t->bits/8;
        if(bytes>pixel_end-pixels) return -1;
        t->pixel_offset=pixels; t->pixel_size=(size_t)bytes; pixels+=(size_t)bytes;
        if(t->bits==8 && (t->palette<0 || (uint32_t)t->palette>=v.palette_count)) return -1;
    }
    if(pixels!=pixel_end || cursor!=size) return -1;
    *out=v;
    return 0;
}

int messiah_3dx_portal(const Messiah3dx *scene,size_t index,Messiah3dxPortal *out) {
    if (!scene || !scene->data || !out || scene->size<128) return -1;
    size_t count=u16(scene->data+22);
    if (index>=count || count>(scene->size-128)/152) return -1;
    const uint8_t *p=scene->data+128+152*index;
    Messiah3dxPortal portal;
    for (unsigned i=0;i<4;++i) for (unsigned j=0;j<3;++j) {
        portal.vertices[i][j]=f32(p+12+i*12+j*4);
        if (!isfinite(portal.vertices[i][j])) return -1;
    }
    for (unsigned i=0;i<5;++i) for (unsigned j=0;j<4;++j) {
        portal.planes[i][j]=f32(p+60+i*16+j*4);
        if (!isfinite(portal.planes[i][j])) return -1;
    }
    portal.destination=s16(p+140);portal.object_id=s16(p+142);
    *out=portal;return 0;
}
static long double portal_distance(const float plane[4],const float point[3]) {
    return (((long double)plane[2]*point[2]+(long double)plane[1]*point[1])+
        (long double)plane[0]*point[0])+plane[3];
}
static int portal_facing(const Messiah3dxPortal *p,double distance,const float view[12],float scale) {
    if (distance>10) {
      MessiahLightProjection projected[3]={0};
      for (unsigned j=0;j<3;++j)
        if (messiah_light_project(p->vertices[j],view,scale,projected+j)) return -1;
      if (projected[0].position[2]>0 && projected[1].position[2]>0 && projected[2].position[2]>0) {
        const float *x=projected[0].screen,*y=projected[1].screen,*z=projected[2].screen;
        if (((long double)y[0]-z[0])*((long double)x[1]-y[1])<
            ((long double)y[1]-z[1])*((long double)x[0]-y[0])) return 0;
      }
    }
    return 1;
}
int messiah_3dx_portal_near_view(const Messiah3dxPortal *p,const float origin[3],const float view[12],float scale) {
    if (!p || !origin || !view || !isfinite(scale)) return -1;
    double sides[5];
    for (unsigned j=0;j<5;++j) {
        sides[j]=(double)portal_distance(p->planes[j],origin);
        if (!isfinite(sides[j])) return -1;
    }
    if (sides[0]<-8 || sides[0]>8) {
      if (sides[0]>=200 || sides[1]>=300 || sides[2]>=300 || sides[3]>=300 || sides[4]>=300) return 0;
    }
    return portal_facing(p,sides[0],view,scale);
}
/* Direct-room rectangle branch. A convex quad clipped against five planes
 * has at most nine vertices. The clipped screen bounds must have area. */
int messiah_3dx_portal_visible(const Messiah3dxPortal *p,const float origin[3],
    const float view[12],float scale,int width,int height) {
    if (width<=0 || height<=0 || !(scale>0)) return -1;
    int near=messiah_3dx_portal_near_view(p,origin,view,scale);
    if (near) return near;
    int facing=portal_facing(p,(double)portal_distance(p->planes[0],origin),view,scale);
    if (facing<=0) return facing;
    const double planes[5][4]={
        {0,0,1,-4},{scale,0,width*.5,0},{-scale,0,width*.5,0},
        {0,scale,height*.5,0},{0,-scale,height*.5,0}
    };
    double polygon[2][10][3];
    size_t count=4;
    for (size_t i=0;i<count;++i) {
        MessiahLightProjection point={0};
        if (messiah_light_project(p->vertices[i],view,scale,&point)) return -1;
        for (unsigned k=0;k<3;++k) polygon[0][i][k]=point.position[k];
    }
    for (unsigned plane=0;plane<5;++plane) {
        double (*src)[3]=polygon[plane%2],(*dst)[3]=polygon[(plane+1)%2];
        const double *n=planes[plane];
        size_t written=0;
        for (size_t i=0;i<count;++i) {
            const double *a=src[(i+count-1)%count],*b=src[i];
            double da=n[0]*a[0]+n[1]*a[1]+n[2]*a[2]+n[3];
            double db=n[0]*b[0]+n[1]*b[1]+n[2]*b[2]+n[3];
            if ((da<0 && db>0) || (da>0 && db<0)) {
                if (written>=10) return -1;
                double t=da/(da-db);
                for (unsigned k=0;k<3;++k) dst[written][k]=a[k]+t*(b[k]-a[k]);
                ++written;
            }
            if (db>=0) {
                if (written>=10) return -1;
                memcpy(dst[written++],b,sizeof dst[0]);
            }
        }
        if (written<3) return 0;
        count=written;
    }
    double low[2]={INFINITY,INFINITY},high[2]={-INFINITY,-INFINITY};
    for (size_t i=0;i<count;++i) {
        for (unsigned k=0;k<2;++k) {
            double projected=polygon[1][i][k]/polygon[1][i][2];
            if (projected<low[k]) low[k]=projected;
            if (projected>high[k]) high[k]=projected;
        }
    }
    return high[0]>low[0] && high[1]>low[1];
}
static int portal_segment(const Messiah3dxPortal *p,const float current[3],const float previous[3],int actor) {
    if (!p || !current || !previous) return -1;
    if (p->destination==-1) return 0;
    long double end=portal_distance(p->planes[0],current),start=portal_distance(p->planes[0],previous);
    if (!isfinite(end) || !isfinite(start)) return -1;
    if ((actor?end>0:end>=-7) || start<0) return 0;
    /* At two coplanar endpoints the PC actor routine produces unordered
     * intersections. Its four JA branches fall through. */
    if (actor && end==start) return 1;
    long double t=1-(-end/(start-end));
    long double point[3];
    for (unsigned j=0;j<3;++j) {
        long double v=previous[j]+t*((long double)current[j]-previous[j]);
        point[j]=actor?(double)v:(float)v;
    }
    for (unsigned i=1;i<5;++i) {
        const float *plane=p->planes[i];
        long double edge=((plane[2]*point[2]+plane[1]*point[1])+plane[0]*point[0])+plane[3];
        if (!isfinite(edge)) return -1;
        if (actor?edge>0:edge>=20) return 0;
    }
    return 1;
}
int messiah_3dx_portal_crossed(const Messiah3dxPortal *p,const float current[3],const float previous[3]) {
    return portal_segment(p,current,previous,0);
}
int messiah_3dx_body_crossed(const Messiah3dxPortal *p,const float current[3],const float previous[3]) {
    return portal_segment(p,current,previous,1);
}
int messiah_3dx_vertex(const Messiah3dx *v,uint32_t mesh,uint32_t vertex,float local[3],double world[3]) {
    if(!v||!v->data||mesh>=v->mesh_count||!local||!world) return -1;
    const MessiahMesh *m=&v->meshes[mesh];
    if(vertex>=m->vertices) return -1;
    for(unsigned k=0;k<3;++k) local[k]=f32(v->data+m->vertex_offset+(size_t)vertex*12+k*4);
    for(unsigned j=0;j<3;++j) {
        double sum=0;
        for(unsigned k=0;k<3;++k) sum+=(double)local[k]*m->matrix[k*3+j];
        world[j]=(double)m->position[j]+sum;
    }
    return 0;
}
int messiah_3dx_mesh_drawable(const Messiah3dx *v,uint32_t mesh) {
    if (!v || !v->data || !v->meshes || mesh>=v->mesh_count) return -1;
    size_t offset=v->meshes[mesh].object_offset;
    if (offset>v->size || v->size-offset<208) return -1;
    return !(u32(v->data+offset+204)&UINT32_C(0x8008));
}
int messiah_3dx_polygon(const Messiah3dx *v,uint32_t mesh,int quad,uint32_t polygon,
                        uint16_t indices[4],float uv[8],int32_t *material) {
    if(!v||!v->data||mesh>=v->mesh_count||!indices||!uv||!material||(quad!=0&&quad!=1)) return -1;
    const MessiahMesh *m=&v->meshes[mesh];
    if(polygon>=(quad?m->quads:m->triangles)) return -1;
    unsigned corners=quad?4:3;
    const uint8_t *p=v->data+(quad?m->quad_offset:m->triangle_offset)+(size_t)polygon*(quad?68:55);
    memset(indices,0,4*sizeof(*indices)); memset(uv,0,8*sizeof(*uv));
    for(unsigned i=0;i<corners;++i) indices[i]=u16(p+i*2);
    for(unsigned i=0;i<corners*2;++i) uv[i]=f32(p+(quad?20:15)+i*4);
    *material=s16(p+(quad?52:39));
    return 0;
}

int messiah_3dx_collision_polygon(const Messiah3dx *v,uint32_t mesh,uint16_t leaf,
                                 Messiah3dxCollisionPolygon *out) {
    Messiah3dxCollisionPolygon polygon={0};
    const MessiahMesh *m;
    const uint8_t *p;
    size_t offset,stride,normal;
    uint32_t index=leaf;
    if (!v || !v->data || !v->meshes || mesh>=v->mesh_count || !out) return -1;
    m=&v->meshes[mesh];
    if (index<m->triangles) {
        offset=m->triangle_offset; stride=55; normal=43; polygon.corners=3;
    } else {
        index-=m->triangles;
        if (index>=m->quads) return -1;
        offset=m->quad_offset; stride=68; normal=56; polygon.corners=4;
    }
    if (offset>v->size || index>=(v->size-offset)/stride) return -1;
    p=v->data+offset+(size_t)index*stride;
    for (unsigned i=0;i<polygon.corners;++i) {
        size_t vertex=u16(p+i*2);
        if (vertex>=m->vertices || m->vertex_offset>v->size ||
            vertex>=(v->size-m->vertex_offset)/12) return -1;
        polygon.indices[i]=(uint16_t)vertex;
        for (unsigned j=0;j<3;++j) {
            polygon.vertices[i][j]=f32(v->data+m->vertex_offset+vertex*12+j*4);
            if (!isfinite(polygon.vertices[i][j])) return -1;
        }
    }
    for (unsigned j=0;j<3;++j) {
        polygon.normal[j]=f32(p+normal+j*4);
        if (!isfinite(polygon.normal[j])) return -1;
    }
    polygon.material=s16(p+(polygon.corners==4?52:39));
    *out=polygon;
    return 0;
}

int messiah_3dx_collision_tree(const Messiah3dx *v,uint32_t ordinal,
                              const uint8_t **data,size_t *size) {
    size_t cursor,remaining,skip;
    if (!v || !v->data || v->size<128 || ordinal>v->mesh_count || !data || !size ||
        v->geometry_end>v->size) return -1;
    skip=u32(v->data+40);
    if (skip>v->size-v->geometry_end) return -1;
    cursor=v->geometry_end+skip; remaining=u32(v->data+44);
    if (remaining>v->size-cursor) return -1;
    for (uint32_t i=0;;++i) {
        size_t count,bytes;
        if (remaining<4) return -1;
        count=u32(v->data+cursor);
        if (count>(remaining-4)/24) return -1;
        bytes=4+count*24;
        if (i==ordinal) { *data=v->data+cursor; *size=bytes; return 0; }
        cursor+=bytes; remaining-=bytes;
    }
}

int messiah_3dx_object_animation(const Messiah3dx *view,size_t mesh,size_t budget,
    Messiah3dxObjectAnimation *out) {
    if (!view || !out || !view->data || view->size<128 || !view->meshes || mesh>=view->mesh_count) return -1;
    const uint8_t *data=view->data;size_t cursor=view->geometry_end,end=cursor;
    if (take(&end,view->size,u32(data+40),1,NULL)) return -1;
    for (size_t i=0;i<=mesh;++i) {
        if (!budget) return -2;
        --budget;size_t object=view->meshes[i].object_offset;
        if (object>view->size || view->size-object<248) return -1;
        if (!u32(data+object+228)) {if (i==mesh) return 1;continue;}
        Messiah3dxObjectAnimation next={0};next.record_offset=cursor;next.linked_mesh=SIZE_MAX;
        size_t header;
        if (take(&cursor,end,1,44,&header)) return -1;
        const uint8_t *p=data+header;
        next.keyframe_count=u16(p+36);next.channel_count=u16(p+38);next.animation_id=u16(p+30);
        next.last_keyframe=(uint16_t)(next.keyframe_count-1);next.last_segment=(uint8_t)next.last_keyframe;
        next.state=p[0];next.mode=p[2];next.frame=u16(p+16);
        uint16_t parent=u16(p+24);
        if (parent!=65535) {
            for (size_t j=0;j<view->mesh_count;++j) {
                if (!budget) return -2;
                --budget;size_t offset=view->meshes[j].object_offset;
                if (offset>view->size || view->size-offset<248) return -1;
                if (u16(data+offset+208)==parent) {next.linked_mesh=j;break;}
            }
            if (next.linked_mesh==SIZE_MAX) return -1;
        }
        if (take(&cursor,end,next.keyframe_count,44,&next.frames_offset)) return -1;
        for (size_t j=0;j<next.keyframe_count;++j) {
            if (!budget) return -2;
            --budget;uint32_t ref=u32(data+next.frames_offset+j*44+20);
            if (ref!=UINT32_MAX && ref>=view->mesh_count) return -1;
        }
        next.channels_offset=cursor;
        if (next.channel_count) for (size_t j=0;j<next.keyframe_count;++j) {
            size_t descriptors;
            if (take(&cursor,end,next.channel_count,8,&descriptors)) return -1;
            for (size_t k=0;k<next.channel_count;++k) {
                if (!budget) return -2;
                --budget;
                if (take(&cursor,end,u16(data+descriptors+k*8+2),4,NULL)) return -1;
            }
        }
        next.record_size=cursor-next.record_offset;
        if (i==mesh) {*out=next;return 0;}
    }
    return -1;
}

int messiah_3dx_spawn_point(const void *input,size_t size,float point[3]) {
    const uint8_t *data=input;
    if (!data || size<128 || !point) return -1;
    float value[3];value[0]=f32(data+112);
    if (!isfinite(value[0])) return -1;
    if (value[0]==-1.0f) return 1;
    value[1]=f32(data+116);value[2]=f32(data+120);
    if (!isfinite(value[1]) || !isfinite(value[2])) return -1;
    memcpy(point,value,sizeof(value));return 0;
}

int messiah_3dx_trigger(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxTrigger *out) {
    if (!view || !out || !view->data || view->size<128 ||
        (view->mesh_count && !view->meshes)) return -1;
    const uint8_t *data=view->data;size_t size=view->size,cursor=view->geometry_end,records;
    size_t count=u16(data+20);
    if (index>=count || take(&cursor,size,u32(data+40),1,NULL) ||
        take(&cursor,size,u32(data+44),1,NULL) || take(&cursor,size,count,68,&records)) return -1;
    Messiah3dxTrigger next={0};next.mesh=SIZE_MAX;
    next.next=index+1<count?index+1:SIZE_MAX;
    for (size_t i=0;i<=index;++i) {
        if (!budget) return -2;
        --budget;size_t offset=records+i*68;const uint8_t *p=data+offset;
        uint16_t flags=u16(p+42);int active=!(flags&0x40) && !(flags&0x2000) && (flags&0x2bf);
        size_t aux=0,payload=0,payload_size=0;
        if (active) {
            if ((flags&0x20) && u32(p+36) && take(&cursor,size,1,152,&aux)) return -1;
            if ((flags&0x200) && u32(p+60)) {
                payload_size=u32(p+60);
                if (take(&cursor,size,payload_size,1,&payload)) return -1;
            }
        }
        if (i==index) {
            next.record_offset=offset;next.flags=flags;next.object_id=(int16_t)s16(p+44);
            next.active=active!=0;next.auxiliary_offset=aux;next.payload_offset=payload;next.payload_size=payload_size;
            if (active && next.object_id>=0) {
                for (size_t m=0;m<view->mesh_count;++m) {
                    if (!budget) return -2;
                    --budget;size_t object=view->meshes[m].object_offset;
                    if (object>size || size-object<248) return -1;
                    if (u16(data+object+208)==(uint16_t)next.object_id) {next.mesh=m;break;}
                }
                if (next.mesh==SIZE_MAX) return -1;
            }
        }
    }
    *out=next;return 0;
}

int messiah_3dx_trigger_geometry(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxTriggerGeometry *out) {
    if (!out) return -1;
    Messiah3dxTrigger trigger;int status=messiah_3dx_trigger(view,index,budget,&trigger);
    if (status) return status;
    const uint8_t *record=view->data+trigger.record_offset;
    Messiah3dxTriggerGeometry next={0};
    if (trigger.flags&0x20) {
        if (trigger.auxiliary_offset) {
            next.kind=2;
            const uint8_t *planes=view->data+trigger.auxiliary_offset+0x3c;
            for (unsigned i=0;i<5;++i) for (unsigned j=0;j<4;++j) {
                float value=f32(planes+16*i+4*j);
                if (!isfinite(value)) return -1;
                next.planes[i][j]=value;
            }
        } else if (u32(record+36)) return -1;
    } else {
        next.kind=1;
        for (unsigned i=0;i<3;++i) {
            next.position[i]=f32(record+12+4*i);
            if (!isfinite(next.position[i])) return -1;
        }
        next.radius=f32(record+36);

    }
    *out=next;return 0;
}

int messiah_3dx_camera_points(const Messiah3dx *view,MessiahTriggerCameraPoint *points,
    size_t capacity,size_t *count,size_t budget) {
    if (!view || !count || !view->data || view->size<128) return -1;
    const uint8_t *data=view->data;size_t size=view->size,n=u16(data+26);
    if (n>capacity) return -2;
    if (n && !points) return -1;
    if (!n) {*count=0;return 0;}
    size_t cursor=view->geometry_end,records,start,triggers=u16(data+20);
    if (take(&cursor,size,u32(data+40),1,NULL) || take(&cursor,size,u32(data+44),1,NULL) ||
        take(&cursor,size,triggers,68,&records)) return -1;
    for (size_t i=0;i<triggers;++i) {
        if (!budget) return -2;
        --budget;const uint8_t *p=data+records+i*68;unsigned flags=u16(p+42);
        if ((flags&0x40) || (flags&0x2000) || !(flags&0x2bf)) continue;
        if ((flags&0x20) && u32(p+36) && take(&cursor,size,1,152,NULL)) return -1;
        if ((flags&0x200) && u32(p+60) && take(&cursor,size,u32(p+60),1,NULL)) return -1;
    }
    if (take(&cursor,size,u16(data+24),64,NULL) || take(&cursor,size,n,16,&start)) return -1;
    if (budget<n) return -2;
    for (size_t i=0;i<n;++i) for (unsigned j=0;j<3;++j)
        if (!isfinite(f32(data+start+i*16+j*4))) return -1;
    for (size_t i=0;i<n;++i) {
        for (unsigned j=0;j<3;++j) points[i].position[j]=f32(data+start+i*16+j*4);
        points[i].next=i+1<n?i+1:SIZE_MAX;
    }
    *count=n;return 0;
}

int messiah_3dx_binding(const Messiah3dx *view,size_t index,size_t budget,
    Messiah3dxBinding *out) {
    if (!view || !out || !view->data || view->size<128 ||
        (view->mesh_count && !view->meshes)) return -1;
    size_t count=u16(view->data+22),cursor=128,records;
    if (index>=count || take(&cursor,view->size,count,152,&records)) return -1;
    if (!budget) return -2;
    --budget;const uint8_t *p=view->data+records+index*152;
    Messiah3dxBinding next={0};next.record_offset=records+index*152;
    next.mesh=SIZE_MAX;next.next=index+1<count?index+1:SIZE_MAX;
    next.selector=u16(p+140);next.object_id=u16(p+142);
    next.serialized_reference=u32(p+144);
    next.lookup=next.selector!=65535 && next.object_id!=65535;
    if (next.lookup) for (size_t i=0;i<view->mesh_count;++i) {
        if (!budget) return -2;
        --budget;size_t offset=view->meshes[i].object_offset;
        if (offset>view->size || view->size-offset<248) return -1;
        if (u16(view->data+offset+208)==next.object_id) {next.mesh=i;break;}
    }
    *out=next;return 0;
}

static int group_pass(const Messiah3dx *view,Messiah3dxGroup *groups,
    Messiah3dxGroupNode *nodes,size_t *budget,int write,size_t *end) {
    const uint8_t *data=view->data;size_t cursor=128,start,global=0;
    size_t ng=u16(data+36),nn=u16(data+38);
    if (take(&cursor,view->size,u16(data+22),152,NULL) ||
        take(&cursor,view->size,ng,16,&start)) return -1;
    for (size_t g=0;g<ng;++g) {
        if (!*budget) return -2;
        --*budget;
        const uint8_t *p=data+start+g*16;size_t count=u16(p),records;
        uint16_t flags=u16(p+8);
        if (count>nn-global || take(&cursor,view->size,count,28,&records)) return -1;
        if (write) groups[g]=(Messiah3dxGroup){start+g*16,global,(uint16_t)count,flags};
        for (size_t j=0;j<count;++j) {
            if (!*budget) return -2;
            --*budget;size_t offset=records+j*28,links,aux=0;
            uint8_t n=data[offset+18];
            if (take(&cursor,view->size,n,4,&links)) return -1;
            for (size_t k=0;k<n;++k) {
                if (!*budget) return -2;
                --*budget;if (u32(data+links+k*4)>=nn) return -1;
            }
            if ((flags&1) && take(&cursor,view->size,1,280,&aux)) return -1;
            if (write) nodes[global+j]=(Messiah3dxGroupNode){offset,links,aux,g,n};
        }
        global+=count;
    }
    if (global!=nn) return -1;
    if (end) *end=cursor;
    return 0;
}
int messiah_3dx_groups(const Messiah3dx *view,Messiah3dxGroup *groups,size_t group_capacity,
    Messiah3dxGroupNode *nodes,size_t node_capacity,size_t budget) {
    if (!view || !view->data || view->size<128) return -1;
    size_t ng=u16(view->data+36),nn=u16(view->data+38);
    if (ng>group_capacity || nn>node_capacity) return -2;
    if ((ng && !groups) || (nn && !nodes)) return -1;
    size_t remaining=budget;int status=group_pass(view,groups,nodes,&remaining,0,NULL);
    if (status) return status;
    if (budget-remaining>remaining) return -2;
    return group_pass(view,groups,nodes,&remaining,1,NULL);
}
int messiah_3dx_group_link(const Messiah3dx *view,const Messiah3dxGroupNode *node,
    size_t index,size_t *target) {
    if (!view || !view->data || view->size<128 || !node || !target || index>=node->links ||
        node->links_offset>view->size || node->links>(view->size-node->links_offset)/4) return -1;
    uint32_t value=u32(view->data+node->links_offset+index*4);
    if (value>=u16(view->data+38)) return -1;
    *target=value;return 0;
}

int messiah_3dx_grid(const Messiah3dx *view,size_t budget,Messiah3dxGrid *out) {
    if (!view || !view->data || view->size<128 || !out) return -1;
    if (!u32(view->data+84)) return 1;
    size_t cursor;int status=group_pass(view,NULL,NULL,&budget,0,&cursor);
    if (status) return status;
    Messiah3dxGrid next={0};next.count=1;
    if (take(&cursor,view->size,1,32,&next.header_offset)) return -1;
    const uint8_t *p=view->data+next.header_offset;
    for (unsigned i=0;i<3;++i) {
        next.origin[i]=f32(p+i*4);
        if (!isfinite(next.origin[i])) return -1;
        next.dimensions[i]=u32(p+16+i*4);
        if (next.dimensions[i] && next.count>SIZE_MAX/next.dimensions[i]) return -1;
        next.count*=next.dimensions[i];
    }
    next.parameter=u32(p+12);
    if (take(&cursor,view->size,next.count,4,&next.cells_offset)) return -1;
    *out=next;return 0;
}
int messiah_3dx_grid_cell(const Messiah3dx *view,const Messiah3dxGrid *grid,
    size_t index,uint32_t *out) {
    if (!view || !view->data || !grid || !out || index>=grid->count ||
        grid->cells_offset>view->size || grid->count>(view->size-grid->cells_offset)/4) return -1;
    *out=u32(view->data+grid->cells_offset+index*4);return 0;
}

static int32_t grid_integer(double value) {
    uint64_t bits;memcpy(&bits,&value,8);
    unsigned exponent=(unsigned)((bits>>52)&2047);
    if (exponent<=1022) return 0;
    uint32_t word=(uint32_t)(bits>>21)|UINT32_C(0x80000000);
    word>>=(1054-exponent)&31;
    if (bits>>63) word=0u-word;
    return (int32_t)(word<UINT32_C(0x80000000)?(int64_t)word:(int64_t)word-INT64_C(4294967296));
}
int messiah_3dx_grid_position(const Messiah3dxGrid *grid,const float position[3],
    Messiah3dxGridPosition *out) {
    if (!grid || !position || !out || !grid->parameter || grid->parameter>INT32_MAX) return -1;
    Messiah3dxGridPosition next={0};size_t count=1;
    long double inverse=1.0L/grid->parameter;
    for (unsigned i=0;i<3;++i) {
        uint32_t n=grid->dimensions[i];
        if (n<2 || n>INT32_MAX || count>SIZE_MAX/n ||
            !isfinite(position[i]) || !isfinite(grid->origin[i])) return -1;
        count*=n;
        long double relative=(long double)position[i]-grid->origin[i];
        if (relative<0) relative=0;
        long double coordinate=relative*inverse;
        int32_t cell=grid_integer((double)coordinate);
        if (cell<0) return -1;
        next.fraction[i]=coordinate-cell;
        if ((uint32_t)cell>=n-1) {cell=(int32_t)n-2;next.fraction[i]=0;}
        if (i==2) next.fraction[i]=(long double)(double)next.fraction[i];
        next.cell[i]=cell;
    }
    if (count!=grid->count) return -1;
    next.base=((size_t)next.cell[2]*grid->dimensions[1]+(size_t)next.cell[1])*
        grid->dimensions[0]+(size_t)next.cell[0];
    *out=next;return 0;
}

int messiah_3dx_grid_sample(const Messiah3dx *view,const Messiah3dxGrid *grid,
    const float position[3],float out[3]) {
    Messiah3dxGridPosition p;
    if (!view || !view->data || !out ||
        messiah_3dx_grid_position(grid,position,&p) ||
        grid->cells_offset>view->size || grid->count>(view->size-grid->cells_offset)/4) return -1;
    long double x=p.fraction[0],y=p.fraction[1];
    long double w[4]={(1-x)*(1-y),x*(1-y),(1-x)*y,x*y};
    size_t row=grid->dimensions[0],plane=row*grid->dimensions[1];
    size_t offsets[4]={0,1,row,row+1};
    uint8_t channels[2][3];
    for (unsigned z=0;z<2;++z) for (unsigned c=0;c<3;++c) {
        long double sum=0;
        for (unsigned i=0;i<4;++i)
            sum+=view->data[grid->cells_offset+(p.base+z*plane+offsets[i])*4+c]*w[i];
        channels[z][c]=(uint8_t)grid_integer((double)sum);
    }
    double complement=(double)(1.0L-p.fraction[2]);
    float next[3];
    for (unsigned c=0;c<3;++c)
        next[c]=(float)(channels[0][c]*(long double)complement+channels[1][c]*p.fraction[2]);
    memcpy(out,next,sizeof(next));return 0;
}

int messiah_3dx_grid_light(const Messiah3dx *view,const Messiah3dxGrid *grid,
    const float position[3],float radius,int refresh,Messiah3dxLightRefresh service,
    void *context,Messiah3dxLightState *state,float out[3]) {
    float value[3];
    if (!state || !out || !isfinite(radius) || (refresh && !service) ||
        !isfinite(state->maximum) || !isfinite(state->last_below_maximum) ||
        messiah_3dx_grid_sample(view,grid,position,value)) return -1;
    Messiah3dxLightState next=*state;
    for (unsigned i=0;i<3;++i) if (!isfinite(next.gain[i])) return -1;
    value[0]=(float)((long double)value[0]*next.gain[0]);
    value[1]=(float)((long double)value[1]*next.gain[1]);
    long double third=(long double)value[2]*next.gain[2];
    long double total=((long double)value[1]+third)+value[0];
    value[2]=(float)third;
    for (unsigned i=0;i<3;++i) if (!isfinite(value[i])) return -1;
    if (!isfinite((float)total)) return -1;
    if (next.maximum>total) next.last_below_maximum=(float)total;
    if (next.maximum<total) next.maximum=(float)total;
    if (refresh && service(context,position,radius,next.contribution)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(next.contribution[i])) return -1;
    for (unsigned i=0;i<3;++i) {
        long double added=(long double)value[i]+next.contribution[i];
        value[i]=(float)added;
        if (!isfinite(value[i])) return -1;
        if (added>255) {
            unsigned first=i==0?1:0,second=i==2?1:2;
            value[first]=(float)((long double)value[first]-(added-255));
            value[second]=(float)((long double)value[second]-((long double)value[i]-255));
            value[i]=255;
        }
    }
    for (unsigned i=0;i<3;++i) if (!isfinite(value[i])) return -1;
    *state=next;memcpy(out,value,sizeof(value));return 0;
}

int messiah_3dx_camera_sequences(const Messiah3dx *view,MessiahCameraSequence *sequences,
    size_t sequence_capacity,MessiahCameraKey *keys,size_t key_capacity,
    size_t *sequence_count,size_t *key_count,size_t budget) {
    if (!view || !view->data || view->size<128 || !sequence_count || !key_count) return -1;
    const uint8_t *data=view->data;size_t size=view->size,n=u16(data+28),nk=u16(data+30);
    if (!n) {*sequence_count=0;*key_count=0;return 0;}
    if (n>sequence_capacity || nk>key_capacity) return -2;
    if (!sequences || (nk && !keys)) return -1;
    size_t cursor=view->geometry_end,records,start,pool,triggers=u16(data+20);
    if (take(&cursor,size,u32(data+40),1,NULL) || take(&cursor,size,u32(data+44),1,NULL) ||
        take(&cursor,size,triggers,68,&records)) return -1;
    for (size_t i=0;i<triggers;++i) {
        if (!budget) return -2;
        --budget;const uint8_t *p=data+records+i*68;unsigned flags=u16(p+42);
        if ((flags&0x40) || (flags&0x2000) || !(flags&0x2bf)) continue;
        if ((flags&0x20) && u32(p+36) && take(&cursor,size,1,152,NULL)) return -1;
        if ((flags&0x200) && u32(p+60) && take(&cursor,size,u32(p+60),1,NULL)) return -1;
    }
    if (take(&cursor,size,u16(data+24),64,NULL) || take(&cursor,size,u16(data+26),16,NULL) ||
        take(&cursor,size,n,80,&start) || take(&cursor,size,nk,48,&pool)) return -1;
    if (budget<n || budget-n<nk) return -2;
    size_t used=0;
    for (size_t i=0;i<n;++i) for (unsigned track=0;track<2;++track) {
        const uint8_t *p=data+start+i*80+16+track*32;uint32_t count=u32(p),present=u32(p+4);
        if (count>INT32_MAX || (count && !present) || count>nk-used) return -1;
        if (present) used+=count;
        for (unsigned j=0;j<2;++j) if (!isfinite(f32(p+8+j*4))) return -1;
        for (unsigned j=0;j<3;++j) if (!isfinite(f32(p+20+j*4))) return -1;
    }
    for (size_t i=0;i<nk;++i) for (unsigned j=1;j<12;++j)
        if (!isfinite(f32(data+pool+i*48+j*4))) return -1;
    for (size_t i=0;i<nk;++i) {
        const uint8_t *p=data+pool+i*48;uint32_t time=u32(p);
        keys[i].time=time<0x80000000u?(int32_t)time:(int32_t)((int64_t)time-4294967296LL);
        keys[i].ease_out=f32(p+4);keys[i].ease_in=f32(p+8);
        for (unsigned j=0;j<3;++j) {
            keys[i].position[j]=f32(p+12+j*4);keys[i].incoming[j]=f32(p+24+j*4);keys[i].outgoing[j]=f32(p+36+j*4);
        }
    }
    used=0;
    for (size_t i=0;i<n;++i) {
        const uint8_t *p=data+start+i*80;MessiahCameraSequence next={0};memcpy(next.name,p,16);
        next.tracks.position_count=u32(p+16);next.tracks.target_count=u32(p+48);
        if (u32(p+20)) {next.tracks.position_keys=keys?keys+used:NULL;used+=next.tracks.position_count;}
        if (u32(p+52)) {next.tracks.target_keys=keys?keys+used:NULL;used+=next.tracks.target_count;}
        for (unsigned j=0;j<2;++j) {next.position_bounds[j]=f32(p+24+j*4);next.target_bounds[j]=f32(p+56+j*4);}
        for (unsigned j=0;j<3;++j) {next.tracks.fixed.position[j]=f32(p+36+j*4);next.tracks.fixed.target[j]=f32(p+68+j*4);}
        sequences[i]=next;
    }
    *sequence_count=n;*key_count=nk;return 0;
}

int messiah_camera_sequence_select(const MessiahCameraSequence *sequences,size_t count,
    const uint8_t *name,size_t name_size,size_t budget,size_t *index,uint8_t *matched) {
    if (!index || !matched || (count && !sequences)) return -1;
    size_t selected=*index;uint8_t found=0;
    if (name) {
        const uint8_t *end=memchr(name,0,name_size);
        if (!end) return -1;
        size_t length=(size_t)(end-name);
        for (size_t i=0;i<count;++i) {
            if (!budget) return -2;
            --budget;
            const uint8_t *stop=memchr(sequences[i].name,0,16);
            if (!stop) return -1;
            if ((size_t)(stop-sequences[i].name)!=length) continue;
            size_t j=0;
            for (;j<length;++j) {
                unsigned a=sequences[i].name[j],b=name[j];
                if (a>='A' && a<='Z') a+=32;
                if (b>='A' && b<='Z') b+=32;
                if (a!=b) break;
            }
            if (j==length) {selected=i;found=1;break;}
        }
    }
    if (selected>=count) return -1;
    *index=selected;*matched=found;return 0;
}
