#include "messiah_particle.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static void put32(uint8_t *p,uint32_t n) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(n>>(i*8));
}
static void putfloat(uint8_t *p,float value) {
    uint32_t bits;memcpy(&bits,&value,4);put32(p,bits);
}
int messiah_particle_init_tail(uint8_t *record,size_t size,
    uint32_t image_frames,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    int random_frame=record[0x148] && !record[0x149];
    if (random_frame && (!image_frames || image_frames>INT32_MAX)) return -1;
    record[0xf0]=0;
    uint32_t draw=messiah_animation_random_next(random);
    putfloat(record+0xec,(float)((long double)draw*0x1.47b0a3dc29000p-21));
    record[0x151]=record[0xcf]=record[0xbb]=0;
    put32(record+0xc4,0);
    if (random_frame) {
        draw=messiah_animation_random_next(random);
        putfloat(record+0xc4,(float)((long double)draw*0x1.0002000000000p-15*(image_frames-1)));
    }
    for (unsigned i=0;i<3;++i) put32(record+0x108+i*4,u32(record+0x108+i*4)&0xfff);
    putfloat(record+0xc0,1);
    record[0x18f]=(u32(record+0x114)||u32(record+0x118)||u32(record+0x11c))?1:0;
    return 0;
}
static float real(const uint8_t *p) {
    uint32_t bits=u32(p);float value;memcpy(&value,&bits,4);return value;
}
int messiah_particle_init_size(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    if (record[0x1dd]) {
        for (unsigned i=0;i<2;++i) {
            uint32_t draw=messiah_animation_random_next(random);
            long double source=real(record+0x1d4+i*4);
            long double amplitude=0x1.5558000555600p-16*source;
            long double baseline=source*0x1.555556p-2;
            putfloat(record+0x140+i*4,(float)(draw*amplitude+baseline));
        }
    }
    unsigned mode=record[0xd7];
    if (mode==1 || mode==2) {
        unsigned raw=record[0x15c]|(unsigned)record[0x15d]<<8;
        int life=raw<32768?(int)raw:(int)raw-65536;
        long double reciprocal=1.0L/life;
        for (unsigned i=0;i<2;++i) {
            long double value=real(record+0x140+i*4);
            if (mode==2) {
                value-=record[0xf8+i];
                putfloat(record+0x140+i*4,(float)record[0xf8+i]);
                putfloat(record+0xd8+i*4,(float)(-(value*reciprocal)));
            } else putfloat(record+0xd8+i*4,(float)(value*reciprocal));
        }
    }
    if (record[0xce]) {
        for (unsigned i=0;i<3;++i) {
            float old=real(record+0x54+i*4);
            float value=(float)((long double)real(record+0x140)*real(record+0x78+i*4)+old);
            putfloat(record+0x1b0+i*4,old);putfloat(record+0x1bc+i*4,old);
            putfloat(record+0x54+i*4,value);putfloat(record+0x60+i*4,value);
        }
    }
    return 0;
}
int messiah_particle_init_spread(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    float delta[6]={0};
    for (unsigned i=0;i<6;++i) {
        long double source=real(record+0x84+i*4);
        /* Original fcomp/je skips zero and unordered (NaN) amplitudes. */
        if (source==0 || source!=source) continue;
        uint32_t draw=messiah_animation_random_next(random);
        unsigned mode=record[0xb4+i];
        if (i<3) {
            long double product=(source*0x1.0002p-15);
            if (mode>1) product*=2;
            product*=draw;
            if (mode==0) delta[i]=(float)(0.0L+product);
            else if (mode==1) delta[i]=(float)(0.0L-product);
            else delta[i]=(float)((product-source)+0.0L);
        } else if (mode<2) {
            long double product=(0x1.5558000555600p-16*source)*draw;
            long double baseline=source*0x1.555556p-2;
            long double sum=product+baseline;
            delta[i]=(float)(mode==0?sum+0.0L:0.0L-sum);
        } else {
            long double product=(0x1.5558000555600p-15*source)*draw;
            long double deviation=product-0x1.5555555555555p-1*source;
            float rounded=(float)(deviation+0.0L);
            long double gap=source*0x1.555556p-2;
            delta[i]=(float)(deviation>=0?(long double)rounded+gap:(long double)rounded-gap);
        }
    }
    for (unsigned i=0;i<6;++i) {
        unsigned offset=i<3?0x54+i*4:0x78+(i-3)*4;
        putfloat(record+offset,(float)((long double)real(record+offset)+delta[i]));
    }
    return 0;
}
static unsigned word(const uint8_t *p) { return p[0]|(unsigned)p[1]<<8; }
static void putword(uint8_t *p,unsigned n) { p[0]=(uint8_t)n;p[1]=(uint8_t)(n>>8); }
int messiah_particle_init_angles(uint8_t *record,size_t size,MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    memcpy(record+0x60,record+0x54,12);memcpy(record+4,record+0x54,12);record[0xd5]=1;
    if (!word(record+0x164) && !word(record+0x16e) && !word(record+0x178)) return 0;
    for (unsigned i=0;i<3;++i) {
        unsigned base=0x15e + i*10;
        if (word(record+base+8)) {
            /* Original perturbs second signed word before first. */
            for (unsigned j=0;j<2;++j) {
                unsigned offset=base+4-j*2,raw=word(record+offset);
                int value=raw<32768?(int)raw:(int)raw-65536;
                uint32_t draw=messiah_animation_random_next(random);
                double result=(double)((long double)draw*0x1.0002p-15*(value/2)+value);
                putword(record+offset,(uint32_t)(int32_t)result);
            }
        }
    }
    for (unsigned i=0;i<3;++i) {
        unsigned base=0x15e + i*10,result=0;
        /* Original uses166 for ALL axes, including Y/Z. */
        if (word(record+base+6) && word(record+0x166)) {
            uint32_t draw=messiah_animation_random_next(random);
            double value=(double)((long double)draw*0x1.ffe4p-4);
            result=(uint32_t)value;
        }
        putword(record+base,result);
    }
    memset(record+0xe0,0,12);return 0;
}
int messiah_particle_init_numeric(uint8_t *record,size_t size,uint32_t image_frames,
    MessiahAnimationRandom *random) {
    if (!record || size!=516 || !random) return -1;
    uint8_t next[516];memcpy(next,record,516);MessiahAnimationRandom rng=*random;
    if (messiah_particle_init_spread(next,516,&rng) ||
        messiah_particle_init_angles(next,516,&rng) ||
        messiah_particle_init_size(next,516,&rng) ||
        messiah_particle_init_tail(next,516,image_frames,&rng)) return -1;
    memcpy(record,next,516);*random=rng;return 0;
}

struct MessiahParticle {
    struct MessiahParticle *next;
    MessiahPikImage *image;
    MessiahParticleScriptState *script;
    uint8_t record[516];
};
struct MessiahParticleList {
    MessiahParticle *first;
    size_t count,capacity;
};
int messiah_particle_list_create(size_t capacity,MessiahParticleList **out) {
    if (!capacity || !out || capacity>SIZE_MAX/sizeof(MessiahParticle)) return -1;
    MessiahParticleList *list=calloc(1,sizeof *list);
    if (!list) return -3;
    list->capacity=capacity;*out=list;return 0;
}
void messiah_particle_list_destroy(MessiahParticleList *list) {
    if (!list) return;
    MessiahParticle *p=list->first;
    while (p) {
        MessiahParticle *next=p->next;
        messiah_particle_script_state_destroy(p->script);messiah_pik_image_release(p->image);free(p);p=next;
    }
    free(list);
}
int messiah_particle_list_insert(MessiahParticleList *list,
    const uint8_t *prepared,size_t size,MessiahPikImage *image,
    MessiahAnimationRandom *random,const MessiahParticle **out) {
    return messiah_particle_list_insert_script(list,prepared,size,image,NULL,random,out);
}
int messiah_particle_list_insert_script(MessiahParticleList *list,
    const uint8_t *prepared,size_t size,MessiahPikImage *image,
    MessiahParticleScriptResource *script,MessiahAnimationRandom *random,
    const MessiahParticle **out) {
    if (!list || !prepared || size!=516 || !image || !random || !out) return -1;
    MessiahPikFrameView view;
    if (messiah_pik_image_frame(image,0,&view)) return -1;
    if (list->count==list->capacity) return -2;
    MessiahParticle *p=malloc(sizeof *p);
    if (!p) return -3;
    if (messiah_pik_image_retain(image)) { free(p);return -3; }
    p->script=NULL;
    if (script && messiah_particle_script_state_create(script,&p->script)) {
        messiah_pik_image_release(image);free(p);return -3;
    }
    p->image=image;memcpy(p->record,prepared,516);
    MessiahAnimationRandom state=*random;
    p->next=list->first;list->first=p; /* Original publication precedes numeric init. */
    if (messiah_particle_init_numeric(p->record,516,view.info.frames,&state)) {
        list->first=p->next;messiah_particle_script_state_destroy(p->script);messiah_pik_image_release(image);free(p);return -1;
    }
    ++list->count;*random=state;*out=p;return 0;
}
const MessiahParticle *messiah_particle_list_first(const MessiahParticleList *list) {
    return list?list->first:NULL;
}
const MessiahParticle *messiah_particle_next(const MessiahParticle *particle) {
    return particle?particle->next:NULL;
}
const uint8_t *messiah_particle_record(const MessiahParticle *particle) {
    return particle?particle->record:NULL;
}
int messiah_particle_frame(const MessiahParticle *particle,size_t frame,MessiahPikFrameView *view) {
    return particle?messiah_pik_image_frame(particle->image,frame,view):-1;
}
int messiah_particle_list_remove(MessiahParticleList *list,const MessiahParticle *particle) {
    if (!list || !particle) return -1;
    MessiahParticle **link=&list->first;
    while (*link && *link!=particle) link=&(*link)->next;
    if (!*link) return -1;
    MessiahParticle *p=*link;*link=p->next;--list->count;
    messiah_particle_script_state_destroy(p->script);messiah_pik_image_release(p->image);free(p);return 0;
}

int messiah_particle_init_vectors(uint8_t *record,size_t size,
    const float position[3],const float direction[3],const float *matrix) {
    if (!record || size!=516 || !position || !direction) return -1;
    for (unsigned i=0;i<3;++i) {
        float p=position[i],d=direction[i];
        if (matrix && !record[0xfa]) {
            long double a=(long double)position[2]*matrix[6+i];
            a+=(long double)matrix[3+i]*position[1];
            a+=(long double)matrix[i]*position[0];
            p=(float)(a+matrix[9+i]);
            a=(long double)direction[2]*matrix[6+i];
            a+=(long double)matrix[3+i]*direction[1];
            a+=(long double)matrix[i]*direction[0];
            d=(float)a;
        }
        putfloat(record+0x54+i*4,p);putfloat(record+0x78+i*4,d);
    }
    putword(record+0x1f2,65535);
    if (record[0xcd]) {
        memcpy(record+0x1c8,record+0x134,12);
        memcpy(record+0x48,record+0x54,12);
        memcpy(record+0x6c,record+0x78,12);
    }
    return 0;
}

int messiah_particle_image_spec(const uint8_t *cmp,size_t size,size_t index,
    MessiahParticleImageSpec *out) {
    MessiahCmpSpan table;size_t count;
    if (!out || messiah_cmp_particles(cmp,size,&table,&count) || index>=count) return -1;
    const uint8_t *record=cmp+table.offset+index*516;
    if ((record[0xce] && !record[0xd2]) || !word(record+0xd0)) return -2;
    MessiahParticleImageSpec next={0};
    next.template_record=(MessiahCmpSpan){table.offset+index*516,516};
    next.header_id=(uint16_t)word(record+0xd0);
    if (messiah_cmp_find_header(cmp,size,next.header_id,&next.header)) return -1;
    const uint8_t *header=cmp+next.header.offset;
    next.header_flags=(uint16_t)word(header+6);
    if (next.header_flags&0x30) return 1;
    if (next.header.length<=542) return -1;
    const uint8_t *path=header+542,*end=memchr(path,0,next.header.length-542);
    if (!end || end==path) return -1;
    next.image_path=(MessiahCmpSpan){next.header.offset+542,(size_t)(end-path)};
    next.radius=(uint16_t)word(header+0x20);
    *out=next;return 0;
}

typedef struct { size_t header_offset;MessiahPikImage *image; } ParticleImageEntry;
struct MessiahParticleImageCache {
    const uint8_t *cmp;
    size_t size,count,capacity;
    MessiahParticleImageLoader loader;
    void *context;
    ParticleImageEntry entries[];
};
int messiah_particle_image_cache_create(const uint8_t *cmp,size_t size,
    size_t capacity,MessiahParticleImageLoader loader,void *context,
    MessiahParticleImageCache **out) {
    MessiahCmpSpan table;size_t count;
    if (!out || !loader || !capacity ||
        capacity>(SIZE_MAX-sizeof(MessiahParticleImageCache))/sizeof(ParticleImageEntry) ||
        messiah_cmp_particles(cmp,size,&table,&count)) return -1;
    MessiahParticleImageCache *cache=calloc(1,sizeof *cache+capacity*sizeof(ParticleImageEntry));
    if (!cache) return -3;
    cache->cmp=cmp;cache->size=size;cache->capacity=capacity;
    cache->loader=loader;cache->context=context;*out=cache;return 0;
}
void messiah_particle_image_cache_destroy(MessiahParticleImageCache *cache) {
    if (!cache) return;
    for (size_t i=0;i<cache->count;++i) messiah_pik_image_release(cache->entries[i].image);
    free(cache);
}
int messiah_particle_image_cache_get(MessiahParticleImageCache *cache,size_t index,
    MessiahParticleImageSpec *spec,MessiahPikImage **image) {
    if (!cache || !spec || !image) return -1;
    MessiahParticleImageSpec resolved;
    int result=messiah_particle_image_spec(cache->cmp,cache->size,index,&resolved);
    if (result) return result;
    for (size_t i=0;i<cache->count;++i) {
        if (cache->entries[i].header_offset==resolved.header.offset) {
            *spec=resolved;*image=cache->entries[i].image;return 0;
        }
    }
    if (cache->count==cache->capacity) return -3;
    MessiahPikImage *loaded=NULL;
    result=cache->loader(cache->context,cache->cmp,cache->size,&resolved,&loaded);
    if (result || !loaded) { messiah_pik_image_release(loaded);return -4; }
    cache->entries[cache->count++]=(ParticleImageEntry){resolved.header.offset,loaded};
    *spec=resolved;*image=loaded;return 0;
}

int messiah_particle_script_spec(const uint8_t *cmp,size_t size,int32_t actor_id,
    MessiahParticleScriptSpec *out) {
    if (!out) return -1;
    if (actor_id==-1) return 1;
    if (actor_id<INT16_MIN || actor_id>INT16_MAX) return -1;
    size_t ordinal;MessiahCmpProgramInfo info;
    if (messiah_cmp_find_actor_program(cmp,size,actor_id,&ordinal) ||
        messiah_cmp_program_info(cmp,size,ordinal,&info) ||
        info.owner_kind!=5 || info.variable_count>INT16_MAX) return -1;
    MessiahParticleScriptSpec next={0};
    next.actor_id=(int16_t)actor_id;next.program_ordinal=ordinal;
    next.variable_count=(uint16_t)info.variable_count;
    next.descriptors=(MessiahCmpSpan){info.variable_offset,(size_t)info.variable_count*8};
    next.vectors.offset=next.descriptors.offset+next.descriptors.length;
    for (size_t i=0;i<info.variable_count;++i) {
        unsigned type=cmp[info.variable_offset+i*8+2];
        if (type==2 || type==5) ++next.vector_count;
    }
    next.vectors.length=(size_t)next.vector_count*12;
    *out=next;return 0;
}

struct MessiahParticleScriptResource {
    size_t references,count,program_ordinal,bytes;
    uint8_t data[];
};
struct MessiahParticleScriptState {
    MessiahParticleScriptResource *resource;
    uint8_t descriptors[];
};
int messiah_particle_script_resource_create(const uint8_t *cmp,size_t size,
    int32_t actor_id,size_t budget,MessiahParticleScriptResource **out) {
    if (!out) return -1;
    MessiahParticleScriptSpec spec;
    int result=messiah_particle_script_spec(cmp,size,actor_id,&spec);
    if (result) return result;
    size_t bytes=spec.descriptors.length+spec.vectors.length;
    if (bytes>SIZE_MAX-sizeof(MessiahParticleScriptResource) ||
        sizeof(MessiahParticleScriptResource)+bytes>budget) return -2;
    MessiahParticleScriptResource *resource=malloc(sizeof *resource+bytes);
    if (!resource) return -3;
    resource->references=1;resource->count=spec.variable_count;
    resource->program_ordinal=spec.program_ordinal;resource->bytes=bytes;
    memcpy(resource->data,cmp+spec.descriptors.offset,bytes);
    size_t cursor=spec.descriptors.length;
    for (size_t i=0;i<resource->count;++i) {
        uint8_t *entry=resource->data+i*8;
        if (entry[2]==2 || entry[2]==5) { put32(entry+4,(uint32_t)cursor);cursor+=12; }
    }
    *out=resource;return 0;
}
void messiah_particle_script_resource_release(MessiahParticleScriptResource *resource) {
    if (resource && !--resource->references) free(resource);
}
int messiah_particle_script_state_create(MessiahParticleScriptResource *resource,
    MessiahParticleScriptState **out) {
    if (!resource || !out) return -1;
    if (resource->references==SIZE_MAX) return -3;
    MessiahParticleScriptState *state=malloc(sizeof *state+resource->count*8);
    if (!state) return -3;
    ++resource->references;state->resource=resource;
    memcpy(state->descriptors,resource->data,resource->count*8);
    *out=state;return 0;
}
void messiah_particle_script_state_destroy(MessiahParticleScriptState *state) {
    if (!state) return;
    messiah_particle_script_resource_release(state->resource);free(state);
}
int messiah_particle_script_table(MessiahParticleScriptState *state,
    uint8_t **descriptors,size_t *count,size_t *program_ordinal) {
    if (!state || !descriptors || !count || !program_ordinal) return -1;
    *descriptors=state->descriptors;*count=state->resource->count;
    *program_ordinal=state->resource->program_ordinal;return 0;
}
int messiah_particle_script_vector(MessiahParticleScriptState *state,size_t index,
    uint8_t **vector) {
    if (!state || !vector || index>=state->resource->count) return -1;
    const uint8_t *entry=state->descriptors+index*8;
    if (entry[2]!=2 && entry[2]!=5) return -1;
    size_t offset=u32(entry+4);MessiahParticleScriptResource *resource=state->resource;
    if (offset<resource->count*8 || offset>resource->bytes || resource->bytes-offset<12) return -1;
    *vector=resource->data+offset;return 0;
}

MessiahParticleScriptState *messiah_particle_script(const MessiahParticle *particle) {
    return particle?particle->script:NULL;
}

int messiah_particle_entry_gate(const uint8_t *record,size_t size,uint8_t mode,
    float value4f7124,float value5bce18) {
    if (!record || size!=516) return -1;
    unsigned raw=word(record+0x15c);
    int field=raw<32768?(int)raw:(int)raw-65536;
    /* Original jb after fcomp also takes the unordered path. */
    if (!mode && field<=2 && value4f7124>=2.0f) return 2;
    /* Original je after fcomp accepts both zero and unordered. */
    if (value5bce18==value5bce18 && value5bce18!=0 && record[0x18c]) return 1;
    return 0;
}

int messiah_particle_scene_gate(uint8_t present,uint8_t enabled,uint8_t loaded,uint8_t mode) {
    if (!present || !enabled || !loaded) return 2;
    return mode?0:3;
}

int messiah_particle_init_identity(uint8_t *record,size_t size,
    const MessiahParticleIdentity *identity) {
    if (!record || size!=516 || !identity) return -1;
    put32(record+0x200,identity->previous);record[0x101]=identity->mode;
    if (identity->override_value==-1) { put32(record+0x180,0);put32(record+0x184,0); }
    else put32(record+0x180,identity->script_variables);
    put32(record+0x14,identity->transform);put32(record+0x10,identity->owner);
    putword(record+0x102,identity->group);record[0x100]=0;
    put32(record,identity->scene);return 0;
}

typedef struct { int16_t actor_id;MessiahParticleScriptResource *resource; } ParticleScriptEntry;
struct MessiahParticleScriptCache {
    const uint8_t *cmp;
    size_t size,count,capacity,resource_budget;
    ParticleScriptEntry entries[];
};
int messiah_particle_script_cache_create(const uint8_t *cmp,size_t size,
    size_t capacity,size_t resource_budget,MessiahParticleScriptCache **out) {
    MessiahCmpStats stats;
    if (!out || !capacity ||
        capacity>(SIZE_MAX-sizeof(MessiahParticleScriptCache))/sizeof(ParticleScriptEntry) ||
        messiah_cmp_scan(cmp,size,&stats,NULL,NULL)) return -1;
    MessiahParticleScriptCache *cache=calloc(1,sizeof *cache+capacity*sizeof(ParticleScriptEntry));
    if (!cache) return -3;
    cache->cmp=cmp;cache->size=size;cache->capacity=capacity;cache->resource_budget=resource_budget;
    *out=cache;return 0;
}
void messiah_particle_script_cache_destroy(MessiahParticleScriptCache *cache) {
    if (!cache) return;
    for (size_t i=0;i<cache->count;++i) messiah_particle_script_resource_release(cache->entries[i].resource);
    free(cache);
}
int messiah_particle_script_cache_get(MessiahParticleScriptCache *cache,int32_t actor_id,
    MessiahParticleScriptResource **out) {
    if (!cache || !out) return -1;
    if (actor_id==-1) return 1;
    if (actor_id<INT16_MIN || actor_id>INT16_MAX) return -1;
    for (size_t i=0;i<cache->count;++i) {
        if (cache->entries[i].actor_id==actor_id) { *out=cache->entries[i].resource;return 0; }
    }
    if (cache->count==cache->capacity) return -2;
    MessiahParticleScriptResource *resource=NULL;
    int result=messiah_particle_script_resource_create(cache->cmp,cache->size,actor_id,cache->resource_budget,&resource);
    if (result) return result;
    cache->entries[cache->count++]=(ParticleScriptEntry){(int16_t)actor_id,resource};
    *out=resource;return 0;
}

int messiah_particle_template_script(uint8_t *record,size_t size,int32_t override_value,
    const MessiahParticleScriptBinding *source) {
    if (!record || size!=516 || override_value<INT16_MIN || override_value>INT16_MAX) return -1;
    if (override_value==-1) {
        put32(record+0x184,0);putword(record+0x152,65535);return 0;
    }
    unsigned raw=word(record+0x152);
    int old=raw<32768?(int)raw:(int)raw-65536;
    if (old==override_value && u32(record+0x184)) return 0;
    if (!source) return -2;
    if (source->count>INT16_MAX) return -1;
    putword(record+0x152,(uint32_t)override_value);
    put32(record+0x184,source->program);put32(record+0x180,source->variables);
    putword(record+0x17c,source->count);return 0;
}

int messiah_particle_template_image(uint8_t *record,size_t size,uint32_t cached_image,
    const MessiahParticleImageBinding *resolved) {
    if (!record || size!=516) return -1;
    if (record[0xce] && !record[0xd2]) return -2;
    uint32_t header=u32(record+0x1f4),image=u32(record+0x1f8);
    unsigned id=word(record+0xd0);
    if (!header && image) return -1; /* Original would dereference null header. */
    if (!header && !id) return -2;
    int lookup=(header && !cached_image) || (!image && id);
    if (lookup && !resolved) return -3;
    if (!record[0xce]) record[0xd2]=1;
    record[0xd3]=record[0xf2];
    if (lookup) {
        if (!resolved->header) return 1;
        put32(record+0x1f4,resolved->header);record[0xd4]=(uint8_t)resolved->flags;
        if (resolved->flags&0x30) return 1;
        put32(record+0x1f8,resolved->image);putword(record+0x104,resolved->radius);
    } else put32(record+0x1f8,cached_image);
    return 0;
}

int messiah_particle_spawn(MessiahParticleList *list,uint8_t *template_record,size_t size,
    const MessiahParticleSpawn *request,const MessiahParticleSpawnServices *services,
    MessiahAnimationRandom *random,uint32_t *rejected,const MessiahParticle **out) {
    if (!list || !template_record || size!=516 || !request || !services || !random || !rejected || !out) return -1;
    int result=messiah_particle_entry_gate(template_record,size,request->identity.mode,
        request->value4f7124,request->value5bce18);
    if (result) { if (result==2) ++*rejected;return result; }
    if (template_record[0xce] && !template_record[0xd2]) return -2;
    if (!services->image) return -1;
    uint32_t cached=0;MessiahParticleImageBinding binding={0};MessiahPikImage *image=NULL;
    if (services->image(services->context,request->template_index,template_record,&cached,&binding,&image)) return -1;
    result=messiah_particle_template_image(template_record,size,cached,&binding);
    if (result) return result==-3?-1:result;
    if (!image || !services->scene) return -1;
    MessiahParticleSpawnScene scene={0};
    if (services->scene(services->context,request->identity.owner,request->identity.group,&scene)) return -1;
    result=messiah_particle_scene_gate(scene.present,scene.enabled,scene.loaded,request->identity.mode);
    if (result==2) { ++*rejected;return 2; }
    if (result==3) {
        if (!services->visible) return -1;
        float point[3];memcpy(point,request->position,12);
        if (scene.transform_visibility) {
            uint8_t temp[516]={0};const float zero[3]={0};
            if (messiah_particle_init_vectors(temp,516,point,zero,scene.visibility_matrix)) return -1;
            memcpy(point,temp+0x54,12);
        }
        int8_t visible=0;
        if (services->visible(services->context,scene.token,point,(float)word(template_record+0x104),&visible)) return -1;
        if (!visible) { ++*rejected;return 2; }
    }
    if (list->count==list->capacity) return -3;
    MessiahParticleScriptResource *script=NULL;MessiahParticleScriptBinding script_binding={0};
    if (request->identity.override_value!=-1) {
        if (!services->script || services->script(services->context,request->identity.override_value,&script_binding,&script) || !script) return -1;
    }
    if (messiah_particle_template_script(template_record,size,request->identity.override_value,&script_binding)) return -1;
    if (script && script->count!=word(template_record+0x17c)) return -1;
    uint8_t prepared[516];memcpy(prepared,template_record,516);
    MessiahParticleIdentity identity=request->identity;identity.scene=scene.token;
    if (messiah_particle_init_identity(prepared,516,&identity) ||
        messiah_particle_init_vectors(prepared,516,request->position,request->direction,request->matrix)) return -1;
    result=messiah_particle_list_insert_script(list,prepared,516,image,script,random,out);
    return result==-2?-3:result;
}

int messiah_particle_visibility(const float position[3],float radius,
    const float camera_planes[5][4],const float (*scene_planes)[4],int8_t *visible) {
    if (!position || !camera_planes || !visible) return -1;
    const float (*planes)[4]=scene_planes?scene_planes:camera_planes;
    unsigned count=scene_planes?4:5;
    long double threshold=-(double)radius;
    for (unsigned i=0;i<count;++i) {
        long double distance=(long double)position[2]*planes[i][2];
        distance+=(long double)planes[i][1]*position[1];
        distance+=(long double)planes[i][0]*position[0];
        distance+=planes[i][3];
        if (!(distance>threshold)) { *visible=0;return 0; }
    }
    *visible=1;return 0;
}

/* Original420040: preserve zero/unordered vectors and extended intermediates. */
static void clip_normalize(float v[3]) {
    long double z=v[2],y=v[1],x=v[0];
    long double squared=(z*z+y*y)+x*x;
    if (squared==0 || isnan(squared)) return;
    long double inverse=1.0L/sqrtl(squared);
    v[0]=(float)(x*inverse);v[2]=(float)(z*inverse);v[1]=(float)(y*inverse);
}
int messiah_particle_scene_planes(const int16_t bounds[4],float projection,
    const float rotation[9],const float origin[3],float planes[4][4]) {
    if (!bounds || !rotation || !origin || !planes) return -1;
    long double scale=1.0L/((long double)projection*(float)0.001f);
    float a[3]={(float)(-(long double)bounds[0]*scale),
                (float)((long double)bounds[2]*scale),1000.0f};
    float b[3]={(float)(-(long double)bounds[1]*scale),
                (float)((long double)bounds[3]*scale),1000.0f};
    /* 47e132 passes a again, not b. Preserve the original double normalization. */
    clip_normalize(a);clip_normalize(a);
    const float axes[4][3]={{1,0,0},{0,1,0},{-1,0,0},{0,-1,0}};
    float result[4][4];
    for (unsigned i=0;i<4;++i) {
        const float *v=i<2?a:b,*axis=axes[i];float n[3];
        n[0]=(float)((long double)axis[2]*v[1]-(long double)v[2]*axis[1]);
        n[1]=(float)((long double)v[2]*axis[0]-(long double)axis[2]*v[0]);
        n[2]=(float)((long double)axis[1]*v[0]-(long double)v[1]*axis[0]);
        clip_normalize(n);
        for (unsigned j=0;j<3;++j) {
            const float *r=rotation+3*j;
            result[i][j]=(float)(((long double)n[2]*r[2]+(long double)r[1]*n[1])+
                                 (long double)r[0]*n[0]);
        }
        result[i][3]=(float)((-(long double)result[i][0]*origin[0]-
                              (long double)result[i][1]*origin[1])-
                              (long double)result[i][2]*origin[2]);
    }
    memcpy(planes,result,sizeof result);return 0;
}
