#include "messiah_light.h"
#include "messiah_collision.h"
#include <math.h>
int messiah_light_refresh(void *context,const float position[3],float radius,
    float contribution[3]) {
    MessiahLightRefreshContext *c=context;
    if (!c) return -1;
    return messiah_light_evaluate(c->lights,c->count,0,position,radius,c->matrix,
        c->projection,c->budget,c->workspace,contribution);
}
int messiah_light_project(const float position[3],const float matrix[12],
    float projection,MessiahLightProjection *out) {
    if (!out || !isfinite(projection)) return -1;
    MessiahLightProjection next=*out;
    if (messiah_collision_transform(position,matrix,1,next.position)) return -1;
    if (next.position[2]!=0) {
        long double scale=(long double)projection/next.position[2];
        next.scale=(float)scale;
        next.screen[0]=(float)(-(long double)next.position[0]*scale);
        next.screen[1]=(float)((long double)next.position[1]*next.scale);
        if (!isfinite(next.scale) || !isfinite(next.screen[0]) || !isfinite(next.screen[1])) return -1;
    }
    *out=next;return 0;
}
static int overlaps(const MessiahLightBounds *light,uint32_t owner,
    const float point[3],float radius) {
    if (light->owner && owner && light->owner!=owner) return 0;
    long double z=(long double)light->position[2]-point[2];
    long double y=(long double)light->position[1]-point[1];
    long double x=(long double)light->position[0]-point[0];
    long double reach=(long double)light->radius+radius;
    return reach*reach>((z*z+y*y)+x*x);
}
int messiah_light_select(const MessiahLightBounds *lights,size_t count,
    uint32_t owner,const float position[3],float radius,size_t budget,
    size_t *indices,size_t capacity,size_t *selected) {
    if ((!lights && count) || !position || !selected || (!indices && capacity) ||
        !isfinite(radius)) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    if (count>budget) return -2;
    size_t n=0;
    for (size_t i=0;i<count;++i) {
        if (!isfinite(lights[i].radius)) return -1;
        for (unsigned j=0;j<3;++j) if (!isfinite(lights[i].position[j])) return -1;
        if (overlaps(&lights[i],owner,position,radius)) ++n;
    }
    if (n>capacity) return -2;
    n=0;
    for (size_t i=0;i<count;++i)
        if (overlaps(&lights[i],owner,position,radius)) indices[n++]=i;
    *selected=n;return 0;
}

static long double plane_value(const float plane[4],const float point[3]) {
    return (((long double)plane[2]*point[2]+(long double)point[1]*plane[1])+
        (long double)point[0]*plane[0])+plane[3];
}
int messiah_light_spotlight(const float direction[3],const float matrix[12],
    MessiahPreparedLight *light) {
    float d[3],planes[2][4];
    if (!light || !isfinite(light->extent) ||
        messiah_collision_transform(direction,matrix,0,d)) return -1;
    long double delta[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(light->projected.position[i])) return -1;
        delta[i]=(long double)light->extent*d[i];
        planes[0][i]=d[i];planes[1][i]=-d[i];
    }
    const float *p=light->projected.position;
    planes[0][3]=(float)(((-(long double)d[0]*(p[0]+delta[0]))-
        (p[1]+delta[1])*d[1])-(p[2]+delta[2])*d[2]);
    planes[1][3]=(float)((((p[0]-delta[0])*d[0])-
        (p[1]-delta[1])*(-(long double)d[1]))-(p[2]-delta[2])*(-(long double)d[2]));
    if (!isfinite(planes[0][3]) || !isfinite(planes[1][3])) return -1;
    for (unsigned i=0;i<2;++i) for (unsigned j=0;j<4;++j) light->planes[i][j]=planes[i][j];
    return 0;
}
int messiah_light_accumulate(const MessiahPreparedLight *lights,size_t count,
    const MessiahLightProjection *point,size_t budget,float out[2][3]) {
    if ((!lights && count) || !point || !out) return -1;
    if (count>budget) return -2;
    if (!count) return 0;
    for (unsigned j=0;j<3;++j) if (!isfinite(point->position[j])) return -1;
    float result[2][3]={{0}};
    for (size_t i=0;i<count;++i) {
        const MessiahPreparedLight *l=&lights[i];long double factor;
        for (unsigned j=0;j<3;++j)
            if (!isfinite(l->color[j]) || !isfinite(l->projected.position[j])) return -1;
        if (!isfinite(l->radius_squared) || !isfinite(l->inverse_squared)) return -1;
        if (l->flags&1) {
            if (!isfinite(l->radius) || !isfinite(l->projected.scale)) return -1;
            for (unsigned j=0;j<2;++j)
                if (!isfinite(point->screen[j]) || !isfinite(l->projected.screen[j])) return -1;
            long double y=(long double)point->screen[1]-l->projected.screen[1];
            long double x=(long double)point->screen[0]-l->projected.screen[0];
            long double squared=y*y+x*x;
            if (!(l->radius_squared>squared)) continue;
            long double projected_radius=(long double)l->radius*l->projected.scale;
            double projected_squared=(double)(projected_radius*projected_radius);
            double distance=(double)squared;
            if (l->projected.position[2]<=0 ||
                (long double)point->position[2]-l->radius>=l->projected.position[2]) continue;
            factor=projected_squared>=distance ? 1.0L-(long double)distance*l->inverse_squared :
                (long double)projected_squared/distance;
        } else {
            long double z=(long double)l->projected.position[2]-point->position[2];
            long double y=(long double)l->projected.position[1]-point->position[1];
            long double x=(long double)l->projected.position[0]-point->position[0];
            long double squared=(z*z+y*y)+x*x;
            if (!(l->radius_squared>squared)) continue;
            double distance=(double)squared;
            if (l->flags&8) factor=1.0L-(long double)l->inverse_squared*distance;
            else if (l->flags&16) {
                for (unsigned p=0;p<2;++p) for (unsigned j=0;j<4;++j)
                    if (!isfinite(l->planes[p][j])) return -1;
                if (plane_value(l->planes[0],point->position)>=0) continue;
                long double plane=plane_value(l->planes[1],point->position);
                if (plane>=0) continue;
                if (!isfinite(l->extent) || l->extent==0) return -1;
                factor=1.0L-fabsl((long double)l->extent+(double)plane)/l->extent;
            } else continue;
        }
        unsigned target=(l->flags&2)?1:0;
        for (unsigned j=0;j<3;++j) {
            result[target][j]=(float)((long double)l->color[j]*factor+result[target][j]);
            if (!isfinite(result[target][j])) return -1;
        }
    }
    for (unsigned i=0;i<2;++i) for (unsigned j=0;j<3;++j) out[i][j]=result[i][j];
    return 0;
}

int messiah_light_evaluate(MessiahLight *lights,size_t count,uint32_t owner,
    const float position[3],float radius,const float matrix[12],float projection,
    size_t budget,MessiahLightWorkspace *workspace,float out[3]) {
    if ((!lights && count) || !position || !matrix || !workspace || !out ||
        (workspace->capacity && (!workspace->prepared || !workspace->indices)) ||
        !isfinite(radius)) return -1;
    if (count>budget) return -2;
    for (unsigned j=0;j<3;++j) if (!isfinite(position[j])) return -1;
    size_t selected=0;
    for (size_t i=0;i<count;++i) {
        MessiahLightBounds bounds={lights[i].owner,{0},lights[i].prepared.radius};
        if (!isfinite(bounds.radius)) return -1;
        for (unsigned j=0;j<3;++j) {
            bounds.position[j]=lights[i].position[j];
            if (!isfinite(bounds.position[j])) return -1;
        }
        if (!overlaps(&bounds,owner,position,radius)) continue;
        if (selected>=workspace->capacity) return -2;
        MessiahPreparedLight *prepared=&workspace->prepared[selected];
        *prepared=lights[i].prepared;
        if (messiah_light_project(lights[i].position,matrix,projection,&prepared->projected)) return -1;
        if ((prepared->flags&16) && messiah_light_spotlight(lights[i].direction,matrix,prepared)) return -1;
        workspace->indices[selected++]=i;
    }
    MessiahLightProjection point=workspace->point;
    if (messiah_light_project(position,matrix,projection,&point)) return -1;
    float accumulators[2][3]={{0}},result[3];
    int rc=messiah_light_accumulate(workspace->prepared,selected,&point,budget,accumulators);
    if (rc) return rc;
    for (unsigned j=0;j<3;++j) {
        result[j]=(float)((long double)accumulators[0][j]+accumulators[1][j]);
        if (result[j]<0) result[j]=0;
        if (result[j]>255) result[j]=255;
    }
    for (size_t i=0;i<selected;++i) lights[workspace->indices[i]].prepared=workspace->prepared[i];
    workspace->point=point;
    for (unsigned j=0;j<3;++j) out[j]=result[j];
    return 0;
}

static float light_float(const uint8_t *p) {
    uint32_t bits=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float result;__builtin_memcpy(&result,&bits,4);return result;
}
static int32_t light_random(uint32_t state[3]) {
    uint32_t a=state[1],b=state[2],c=(a^b)+state[0];a-=b^c;
    state[0]=c;state[1]=a;state[2]=b+a+c;
    uint32_t high=a>>16;return high<32768?(int32_t)high:(int32_t)high-65536;
}
int messiah_light_update(MessiahLightRuntime *runtime,const uint8_t *record,
    size_t size,int eligible,uint32_t random[3],int *expired) {
    if (!runtime || !random || !expired || (eligible!=0 && eligible!=1) ||
        (eligible && (!record || size<103))) return -1;
    MessiahLightRuntime next=*runtime;uint32_t rng[3]={random[0],random[1],random[2]};
    if (eligible) {
        float t[21];
        for (unsigned i=0;i<21;++i) {t[i]=light_float(record+8+i*4);if (!isfinite(t[i])) return -1;}
        float extent=light_float(record+98);
        if (!isfinite(extent) || !isfinite(next.factor) || !isfinite(next.phase) ||
            !isfinite(next.base_radius)) return -1;
        long double radius=next.base_radius;
        if (next.factor!=1) {
            int64_t remaining=next.remaining<0x80000000u?next.remaining:(int64_t)next.remaining-4294967296LL;
            int64_t total=next.total<0x80000000u?next.total:(int64_t)next.total-4294967296LL;
            if (!total) return -1;
            radius=(1.0L-next.factor)*next.base_radius*((long double)remaining/total)+
                (long double)next.factor*next.base_radius;
        }
        next.light.prepared.radius=(float)radius;
        long double r[3];for (unsigned i=0;i<3;++i) r[i]=light_random(rng)*(1.0L/32768);
        for (unsigned i=0;i<3;++i) {
            next.light.position[i]=(float)(t[1+i]*r[i]+next.base_position[i]);
            next.light.prepared.color[i]=(float)(t[4+i]*r[(i+1)%3]+next.base_color[i]);
        }
        next.light.prepared.radius=(float)((long double)next.light.prepared.radius+t[7]*r[0]);
        next.light.prepared.extent=(float)(t[8]*r[2]+extent);
        long double sine;
#if defined(__i386__) || defined(__x86_64__)
        /* Preserve original FSIN range reduction and out-of-range behavior. */
        __asm__("fsin" : "=t"(sine) : "0"((long double)next.phase));
#else
        sine=sinl((long double)next.phase);
#endif
        for (unsigned i=0;i<3;++i) {
            next.light.position[i]=(float)((long double)next.light.position[i]+t[10+i]*sine);
            next.light.prepared.color[i]=(float)((long double)next.light.prepared.color[i]+t[13+i]*sine);
        }
        next.light.prepared.radius=(float)((long double)next.light.prepared.radius+t[16]*sine);
        next.light.prepared.extent=(float)((long double)next.light.prepared.extent+t[17]*sine);
        next.phase=(float)((long double)next.phase+t[9]);
        if ((t[18]!=0 || t[19]!=0 || t[20]!=0) &&
            messiah_collision_transform(next.light.direction,next.rotation,0,next.light.direction)) return -1;
        long double square=(long double)next.light.prepared.radius*next.light.prepared.radius;
        if (!square) return -1;
        next.light.prepared.radius_squared=(float)square;
        next.light.prepared.inverse_squared=(float)(1.0L/square);
        for (unsigned i=0;i<3;++i)
            if (!isfinite(next.light.position[i]) || !isfinite(next.light.prepared.color[i])) return -1;
        if (!isfinite(next.phase) || !isfinite(next.light.prepared.extent) ||
            !isfinite(next.light.prepared.radius_squared) || !isfinite(next.light.prepared.inverse_squared)) return -1;
    }
    int removed=0;if (next.remaining) removed=--next.remaining==0;
    *runtime=next;for (unsigned i=0;i<3;++i) random[i]=rng[i];*expired=removed;return 0;
}

static long double light_trig(long double angle,int cosine) {
#if defined(__i386__) || defined(__x86_64__)
    long double result;
    if (cosine) __asm__("fcos" : "=t"(result) : "0"(angle));
    else __asm__("fsin" : "=t"(result) : "0"(angle));
    return result;
#else
    return cosine?cosl(angle):sinl(angle);
#endif
}
static int light_rotation(const uint8_t *record,float out[12]) {
    float s[3],c[3];
    for (unsigned i=0;i<3;++i) {
        float angle=light_float(record+80+i*4);
        if (!isfinite(angle)) return -1;
        long double product=(long double)0x1.921fb6p-10f*angle;
        s[i]=(float)(double)light_trig(i?(long double)(double)product:product,0);
        c[i]=(float)(double)light_trig((long double)(double)product,1);
    }
    float x[12]={1,0,0,0,c[0],s[0],0,-s[0],c[0],0,0,0};
    float y[12]={c[1],0,-s[1],0,1,0,s[1],0,c[1],0,0,0};
    float z[12]={c[2],s[2],0,-s[2],c[2],0,0,0,1,0,0,0},combined[12]={0};
    for (unsigned i=0;i<3;++i)
        if (messiah_collision_transform(y+i*3,z,0,combined+i*3)) return -1;
    for (unsigned i=0;i<3;++i)
        if (messiah_collision_transform(x+i*3,combined,0,out+i*3)) return -1;
    out[9]=out[10]=out[11]=0;return 0;
}
int messiah_light_init(const uint8_t *record,size_t size,uint32_t owner,
    const float position[3],const float color[4],const float direction[3],
    float radius,MessiahLightRuntime *out) {
    if (!record || size<103 || !position || !color || !out || !isfinite(radius) || radius==0) return -1;
    MessiahLightRuntime next={0};
    next.light.owner=record[93]?0:owner;
    next.light.prepared.flags=(uint32_t)record[0]|(uint32_t)record[1]<<8|(uint32_t)record[2]<<16|(uint32_t)record[3]<<24;
    next.remaining=(uint32_t)record[94]|(uint32_t)record[95]<<8|(uint32_t)record[96]<<16|(uint32_t)record[97]<<24;
    next.total=next.remaining;next.factor=light_float(record+8);next.light.prepared.extent=light_float(record+98);
    if (!isfinite(next.factor) || !isfinite(next.light.prepared.extent)) return -1;
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(position[i]) || (direction && !isfinite(direction[i]))) return -1;
        next.light.position[i]=next.base_position[i]=position[i];
        if (direction) next.light.direction[i]=direction[i];
    }
    for (unsigned i=0;i<4;++i) {if (!isfinite(color[i])) return -1;next.base_color[i]=color[i];}
    next.base_radius=next.light.prepared.radius=radius;
    long double square=(long double)radius*radius;
    next.light.prepared.radius_squared=(float)square;
    next.light.prepared.inverse_squared=(float)(1.0L/square);
    if (!isfinite(next.light.prepared.radius_squared) || !isfinite(next.light.prepared.inverse_squared) ||
        light_rotation(record,next.rotation)) return -1;
    *out=next;return 0;
}

static int light_registry_valid(const MessiahLightRegistry *r) {
    return r && r->count<=r->capacity && r->capacity<=SIZE_MAX/sizeof(*r->entries) &&
        (!r->capacity || r->entries);
}
int messiah_light_insert(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,size_t index,uint32_t id,uint32_t owner,const float position[3],
    const float color[4],const float direction[3],float radius,size_t budget) {
    if (!light_registry_valid(registry) || !templates || bytes%103 || index>=bytes/103 || !id) return -1;
    if (registry->count==registry->capacity || registry->count>budget) return -2;
    for (size_t i=0;i<registry->count;++i) if (registry->entries[i].id==id) return -1;
    MessiahLightEntry entry={0};entry.id=id;entry.template_index=index;
    if (messiah_light_init(templates+index*103,103,owner,position,color,direction,radius,&entry.runtime)) return -1;
    for (size_t i=registry->count;i>0;--i) registry->entries[i]=registry->entries[i-1];
    registry->entries[0]=entry;++registry->count;return 0;
}
int messiah_light_tick(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,const MessiahLightOwner *owners,size_t owner_count,
    MessiahLightEntry *scratch,size_t capacity,size_t budget,MessiahLightTick *stats) {
    if (!light_registry_valid(registry) || !stats || bytes%103 ||
        (registry->count && (!templates || !scratch)) || (owner_count && !owners)) return -1;
    if (capacity<registry->count) return -2;
    for (size_t i=0;i<owner_count;++i) {
        if (!budget--) return -2;
        if (!owners[i].owner) return -1;
        for (size_t j=0;j<i;++j) {
            if (!budget--) return -2;
            if (owners[i].owner==owners[j].owner) return -1;
        }
    }
    uint32_t random[3]={registry->random[0],registry->random[1],registry->random[2]};
    MessiahLightTick next={0};size_t survivors=0;
    for (size_t i=0;i<registry->count;++i) {
        if (!budget--) return -2;
        MessiahLightEntry entry=registry->entries[i];
        if (!entry.id || entry.template_index>=bytes/103) return -1;
        for (size_t j=0;j<i;++j) {
            if (!budget--) return -2;
            if (registry->entries[j].id==entry.id) return -1;
        }
        uint32_t owner=entry.runtime.light.owner;int eligible=!owner,found=!owner;
        for (size_t j=0;owner && j<owner_count;++j) {
            if (!budget--) return -2;
            if (owners[j].owner==owner) {found=1;eligible=owners[j].enabled && owners[j].loaded;break;}
        }
        if (!found) return -1;
        int expired;
        if (messiah_light_update(&entry.runtime,templates+entry.template_index*103,103,eligible,random,&expired)) return -1;
        ++next.visited;next.eligible+=(size_t)eligible;next.removed+=(size_t)expired;
        if (!expired) scratch[survivors++]=entry;
    }
    for (size_t i=0;i<survivors;++i) registry->entries[i]=scratch[i];
    registry->count=survivors;
    for (unsigned i=0;i<3;++i) registry->random[i]=random[i];
    *stats=next;return 0;
}

int messiah_light_registry_evaluate(MessiahLightRegistry *registry,uint32_t owner,
    const float position[3],float radius,const float matrix[12],float projection,
    size_t budget,MessiahLight *scratch,size_t capacity,
    MessiahLightWorkspace *workspace,float out[3]) {
    if (!light_registry_valid(registry) || (registry->count && !scratch)) return -1;
    if (capacity<registry->count || budget<registry->count) return -2;
    for (size_t i=0;i<registry->count;++i) scratch[i]=registry->entries[i].runtime.light;
    int rc=messiah_light_evaluate(scratch,registry->count,owner,position,radius,
        matrix,projection,budget,workspace,out);
    if (rc) return rc;
    for (size_t i=0;i<registry->count;++i)
        registry->entries[i].runtime.light.prepared=scratch[i].prepared;
    return 0;
}
int messiah_light_registry_refresh(void *context,const float position[3],
    float radius,float contribution[3]) {
    MessiahLightRegistryRefreshContext *c=context;
    if (!c) return -1;
    return messiah_light_registry_evaluate(c->registry,0,position,radius,c->matrix,
        c->projection,c->budget,c->scratch,c->capacity,c->workspace,contribution);
}

int messiah_light_spawn(MessiahLightRegistry *registry,const uint8_t *templates,
    size_t bytes,size_t index,uint32_t id,uint32_t owner,float selector,float gate,
    const float actor_position[3],const float vector_position[3],
    const float *bones,size_t bone_count,const float color[4],const float direction[3],
    float radius,size_t budget) {
    if (!templates || bytes%103 || index>=bytes/103 || !isfinite(selector) || !isfinite(gate)) return -1;
    const float *position=selector<0?vector_position:actor_position;
    if (selector>0) {
        if (!bones) return 1;
        /* Same custom x86 conversion used by the original bone selector. */
        double value=selector;uint64_t bits;__builtin_memcpy(&bits,&value,8);
        unsigned exponent=(unsigned)((bits>>52)&2047);uint32_t cell=0;
        if (exponent>1022) cell=((uint32_t)(bits>>21)|UINT32_C(0x80000000))>>((1054-exponent)&31);
        if (cell>INT32_MAX || cell>=bone_count || bone_count>SIZE_MAX/(12*sizeof(float))) return -1;
        position=bones+(size_t)cell*12+9;
    }
    if (gate!=0 && templates[index*103+102]) return 1;
    return messiah_light_insert(registry,templates,bytes,index,id,owner,position,color,direction,radius,budget);
}
