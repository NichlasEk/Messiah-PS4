#include "messiah_model_instance.h"
#include <stdlib.h>
struct MessiahModelInstance { MessiahModelInstanceView view; };
MessiahModelInstanceView *messiah_model_instance_get(MessiahModelInstance *instance) {
    return instance?&instance->view:NULL;
}
void messiah_model_instance_destroy(MessiahModelInstance *instance) {
    if (!instance) return;
    free(instance->view.rotations.entries);
    free(instance->view.records);free(instance->view.vectors);
    free(instance->view.indices);free(instance->view.pairs);free(instance);
}
int messiah_model_instance_create(const MessiahModel *model,uint8_t actor_flags,
    uint16_t header_capacity,size_t memory_limit,MessiahModelInstance **out) {
    const MessiahModelView *resource=messiah_model_get(model);
    if (!resource || !out) return -1;
    size_t vectors=0,records=0,indices=0;
    if (!(actor_flags&0x20) || resource->node_count) {
        if (header_capacity) {
            /* x87 products are stored asdouble before original integer truncation.
             * Domain is u16 so casts are defined and match the bitwise converter. */
            double v=(double)((long double)header_capacity*(long double)1.2);
            vectors=(size_t)v;
            records=(size_t)(double)((long double)vectors*(long double)0.8);
            indices=(size_t)(double)((long double)vectors*(long double)0.6);
        } else {vectors=19000;records=15200;indices=11400;}
    }
    size_t required=sizeof(MessiahModelInstance);
    if (!(actor_flags&0x20) || resource->node_count)
        required+=(records?records*84:1)+(vectors?vectors*12:1)+
            (indices?indices*16:1)+(vectors?vectors*6:1);
    if (required>memory_limit) return -2;
    MessiahModelInstance *instance=calloc(1,sizeof(*instance));
    if (!instance) return -3;
    MessiahModelInstanceView *v=&instance->view;
    v->model=model;v->flags=0x25;v->channel_mask=0xffff;v->opacity=255;
    for (unsigned i=0;i<4;++i) v->factors[i]=1;
    v->record_capacity=records;v->vector_capacity=vectors;v->index_capacity=indices;
    v->record_limit=(uint16_t)records;v->vector_limit=(uint16_t)vectors;v->index_limit=(uint16_t)indices;
    if (!(actor_flags&0x20) || resource->node_count) {
        v->buffer_flags[0]=v->buffer_flags[1]=0x400000;
        v->records=malloc(records?records*84:1);v->vectors=malloc(vectors?vectors*12:1);
        v->indices=malloc(indices?indices*16:1);v->pairs=malloc(vectors?vectors*6:1);
        if (!v->records || !v->vectors || !v->indices || !v->pairs) {
            messiah_model_instance_destroy(instance);return -3;
        }
    }
    *out=instance;return 0;
}

int messiah_model_instance_create_for_actor(const MessiahModel *model,
    const MessiahActorModelSpec *spec,const MessiahActorInstance *actor,
    unsigned quality,size_t memory_limit,MessiahModelInstance **out) {
    if (!spec || !actor || quality>2) return -1;
    const MessiahCmpActor *a=&actor->definition,*b=&spec->definition;
    if (a->actor_id!=b->actor_id || a->header_id!=b->header_id ||
        a->header_offset!=b->header_offset || a->descriptor_offset!=b->descriptor_offset ||
        a->program_ordinal!=b->program_ordinal) return -1;
    return messiah_model_instance_create(model,(uint8_t)actor->actor_flags,
        spec->instance_capacity[quality],memory_limit,out);
}

int messiah_model_instance_effect23(MessiahModelInstance *instance,const uint8_t *op,
    size_t size,const MessiahScalarScope *scope) {
    if (!instance) return -1;
    uint16_t flags;
    if (messiah_model_material_get(instance->view.model,0,&flags)) return -1;
    int rc=messiah_model_effect23(&flags,&instance->view.effect_value,op,size,scope);
    if (messiah_model_material_set(instance->view.model,0,flags)) return -1;
    return rc;
}
