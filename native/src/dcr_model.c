#include "messiah_dcr_model.h"
#include <stdlib.h>
#include <string.h>
typedef struct { size_t references,count;uint16_t flags[]; } MaterialState;
struct MessiahModel { MessiahModelView view;uint8_t *geometry;MaterialState *materials; };
static unsigned word(const uint8_t *p) {return p[0]|(unsigned)p[1]<<8;}
static uint32_t dword(const uint8_t *p) {return word(p)|(uint32_t)word(p+2)<<16;}
static void store_float(uint8_t *p,float value) {
    uint32_t bits;memcpy(&bits,&value,4);
    for (unsigned i=0;i<4;++i)p[i]=(uint8_t)(bits>>(8*i));
}
static int aliases(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return an && bn && (x>=y?x-y<bn:y-x<an);
}
const MessiahModelView *messiah_model_get(const MessiahModel *model) {return model?&model->view:NULL;}
void messiah_model_destroy(MessiahModel *model) {
    if (!model) return;
    free((void *)model->view.geometry);free((void *)model->view.cache);
    free((void *)model->view.groups);free((void *)model->view.parts);
    free((void *)model->view.textures);free((void *)model->view.vertices);
    if (model->materials && !--model->materials->references) free(model->materials);
    free(model);
}
static int model_create(const MessiahModel *source,const void *dcr,size_t dcr_size,
    const void *cache,size_t cache_size,float scale,unsigned depth,unsigned flags,
    uint16_t material_flags,size_t budget,MessiahModel **out) {
    const MessiahModelView *shared=messiah_model_get(source);
    MessiahDcr raw;MessiahDcrGeometry spans;
    if (!out || !cache || cache_size<2 || (!shared && (flags&0x80)) ||
        aliases(out,sizeof(*out),dcr,dcr_size) || aliases(out,sizeof(*out),cache,cache_size) ||
        messiah_dcr_open(dcr,dcr_size,&raw)) return -1;
    if (shared && (raw.data[0]!=1 || !shared->texture_count || !shared->textures)) return -1;
    int result=messiah_dcr_geometry(&raw,budget,&spans);
    if (result) return result;
    MessiahModel *model=calloc(1,sizeof(*model));
    if (!model) return -3;
    MessiahModelView *v=&model->view;
    v->geometry_size=dcr_size;v->cache_size=cache_size;v->spans=spans;
    v->node_offset=raw.node_offset;v->node_count=raw.node_count;
    v->part_count=raw.data[0];v->texture_count=shared?1:word(cache);
    v->depth=depth;v->flags=flags;v->material_flags=material_flags;
    uint8_t *scaled=malloc(dcr_size),*prepared=malloc(dcr_size),*geometry=malloc(dcr_size);
    uint8_t *owned_cache=malloc(cache_size);
    MessiahDcrNode *nodes=calloc(raw.node_count?raw.node_count:1,sizeof(*nodes));
    MessiahDcrGroup *groups=calloc(spans.group_count?spans.group_count:1,sizeof(*groups));
    MessiahDcrMaterialPart *parts=calloc(v->part_count?v->part_count:1,sizeof(*parts));
    MessiahDcrMaterialTexture *textures=calloc(v->texture_count?v->texture_count:1,sizeof(*textures));
    MessiahDcrVertex *vertices=(flags&0x40)?calloc(spans.vertex_count?spans.vertex_count:1,sizeof(*vertices)):NULL;
    model->geometry=geometry;v->geometry=geometry;v->cache=owned_cache;v->groups=groups;v->parts=parts;
    v->textures=textures;v->vertices=vertices;
    result=-3;
    if (!scaled || !prepared || !geometry || !owned_cache || !nodes || !groups || !parts || !textures || ((flags&0x40) && !vertices)) goto finish;
    memcpy(scaled,dcr,dcr_size);memcpy(owned_cache,cache,cache_size);
    float header;
    result=messiah_dcr_prepare(&raw,scale,nodes,raw.node_count,&header);
    if (result) goto finish;
    store_float(scaled+8,header);memcpy(scaled+raw.node_offset,nodes,raw.node_count*sizeof(*nodes));
    MessiahDcr scaled_view=raw;scaled_view.data=scaled;
    result=messiah_dcr_geometry_prepare(&scaled_view,budget,prepared,dcr_size);
    if (result) goto finish;
    if (flags&0x40) {
        result=messiah_dcr_vertices(prepared,dcr_size,spans.vertex_offset,spans.vertex_count,scale,vertices,spans.vertex_count);
        if (result) goto finish;
    }
    if (shared) {
        textures[0]=shared->textures[0];
        parts[0]=(MessiahDcrMaterialPart){0,0,textures[0].width,textures[0].height,0,256,256};
    } else {
        result=messiah_dcr_material_cache(owned_cache,cache_size,v->part_count,depth,parts,v->part_count,textures,v->texture_count);
        if (result<0) goto finish;
    }
    result=messiah_dcr_uv_prepare(prepared,dcr_size,parts,v->part_count,flags,budget,geometry,dcr_size);
    if (result) goto finish;
    /* Capture actual post-loader counts: transformed files are not raw DCRs. */
    size_t n=0;v->spans.record_count=0;
    for (size_t i=0;i<v->part_count;++i) {
        size_t at=dword(geometry+40+i*4);
        if (at>dcr_size || dcr_size-at<36 || geometry[at]>(dcr_size-at-36)/4) {result=-1;goto finish;}
        for (size_t j=0;j<geometry[at];++j) {
            size_t sub=dword(geometry+at+36+j*4);
            if (n>=spans.group_count || sub>dcr_size || dcr_size-sub<8) {result=-1;goto finish;}
            size_t count=(size_t)geometry[at+1]*256+geometry[sub],records=dword(geometry+sub+4);
            if (records>dcr_size || count>(dcr_size-records)/10) {result=-1;goto finish;}
            if (count>SIZE_MAX-v->spans.record_count) {result=-1;goto finish;}
            v->spans.record_count+=count;
            groups[n++]=(MessiahDcrGroup){i,j,at,sub,records,count,(uint16_t)word(geometry+at+2),0};
        }
    }
    if (n!=spans.group_count) {result=-1;goto finish;}
    if (source) {
        if (!source->materials || !source->materials->count) {result=-1;goto finish;}
        if (source->materials->references==SIZE_MAX) {result=-2;goto finish;}
        model->materials=source->materials;++model->materials->references;
    } else {
        size_t bytes=sizeof(MaterialState)+v->texture_count*sizeof(uint16_t);
        model->materials=malloc(bytes);
        if (!model->materials) {result=-3;goto finish;}
        model->materials->references=1;model->materials->count=v->texture_count;
        for (size_t i=0;i<v->texture_count;++i) model->materials->flags[i]=material_flags;
    }
finish:
    free(nodes);free(scaled);free(prepared);
    if (result) messiah_model_destroy(model);else *out=model;
    return result;
}

uint16_t messiah_model_material_flags_from_class(uint32_t header_class) {
    return (header_class&0x10)?0x80:0;
}
int messiah_model_color_key_enabled(uint16_t flags,int disabled) {
    return (flags&0x80)!=0 && !disabled;
}

int messiah_model_create_cached(const void *dcr,size_t dcr_size,
    const void *cache,size_t cache_size,float scale,unsigned depth,unsigned flags,
    uint16_t material_flags,size_t budget,MessiahModel **out) {
    return model_create(NULL,dcr,dcr_size,cache,cache_size,scale,depth,flags,material_flags,budget,out);
}
int messiah_model_create_shared(const void *dcr,size_t dcr_size,
    const MessiahModel *source,float scale,unsigned flags,size_t budget,MessiahModel **out) {
    const MessiahModelView *shared=messiah_model_get(source);
    if (!shared) return -1;
    return model_create(source,dcr,dcr_size,shared->cache,shared->cache_size,scale,
        shared->depth,flags|0x80,shared->material_flags,budget,out);
}

int messiah_model_part_chroma(const MessiahModel *model,uint32_t selector,uint32_t mask) {
    if (!model || selector>INT32_MAX) return -1;
    size_t part=selector?selector-1:0;
    if (part>=model->view.part_count) return 0;
    size_t offset=dword(model->geometry+40+4*part);
    /* Each part header was validated during model_create. PC 45cdb2. */
    uint8_t *high=model->geometry+offset+21;
    *high=(uint8_t)((*high&~4u)|((mask&0x80)?4u:0u));
    return 0;
}

int messiah_model_material_get(const MessiahModel *model,size_t texture,uint16_t *flags) {
    if (!model || !flags || !model->materials || texture>=model->view.texture_count ||
        texture>=model->materials->count) return -1;
    *flags=model->materials->flags[texture];return 0;
}
int messiah_model_material_set(const MessiahModel *model,size_t texture,uint16_t flags) {
    if (!model || !model->materials || texture>=model->view.texture_count ||
        texture>=model->materials->count) return -1;
    model->materials->flags[texture]=flags;return 0;
}
