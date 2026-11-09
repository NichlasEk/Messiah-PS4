#include "messiah_world_actor.h"
#include "messiah_pose.h"
#include <stdlib.h>
#include <string.h>
typedef struct { uint64_t handle;MessiahWorldActor state; } Slot;
struct MessiahWorldActors { size_t count,capacity;uint64_t next;Slot slots[]; };
static void release(MessiahWorldActor *a) {
    messiah_model_instance_destroy(a->model_instance);
    free(a->animations.parts);free(a->animations.groups);
    free(a->actor.variables.data);memset(a,0,sizeof *a);
}
int messiah_world_actors_create(size_t capacity,size_t limit,MessiahWorldActors **out) {
    if (!out || !capacity || capacity>(SIZE_MAX-sizeof(MessiahWorldActors))/sizeof(Slot)) return -1;
    size_t bytes=sizeof(MessiahWorldActors)+capacity*sizeof(Slot);
    if (bytes>limit) return -2;
    MessiahWorldActors *w=calloc(1,bytes);if (!w) return -3;
    w->capacity=capacity;w->next=1;*out=w;return 0;
}
void messiah_world_actors_destroy(MessiahWorldActors *w) {
    if (!w) return;
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle) release(&w->slots[i].state);
    free(w);
}
MessiahWorldActor *messiah_world_actor_get(MessiahWorldActors *w,uint64_t handle) {
    if (!w || !handle) return NULL;
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle==handle) return &w->slots[i].state;
    return NULL;
}
int messiah_world_actor_remove(MessiahWorldActors *w,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);if (!a) return -1;
    for (size_t i=0;i<w->capacity;++i) if (&w->slots[i].state==a) {
        release(a);w->slots[i].handle=0;--w->count;return 0;
    }
    return -1;
}
size_t messiah_world_actor_count(const MessiahWorldActors *w) {return w?w->count:0;}
int messiah_world_actor_spawn(MessiahWorldActors *w,const uint8_t *cmp,
    size_t size,int32_t id,const MessiahModel *model,unsigned quality,
    uint32_t scene,uint32_t serial,const float spawn[3],size_t limit,uint64_t *handle) {
    if (!w || !handle || !model || !scene || !spawn || quality>2) return -1;
    if (w->count==w->capacity || w->next==UINT64_MAX) return -2;
    MessiahActorModelSpec spec;MessiahWorldActor a={0};
    if (messiah_actor_model_spec(cmp,size,id,&spec)) return -1;
    int rc=messiah_actor_instance_init(cmp,size,id,&a.actor);
    if (rc && rc!=-2) return rc;
    size_t locals=a.actor.variables.size;
    if (locals>limit) return -2;
    if (locals) {
        a.actor.variables.data=malloc(locals);if (!a.actor.variables.data) return -3;
        a.actor.variables.capacity=locals;
        rc=messiah_actor_instance_init(cmp,size,id,&a.actor);
        if (rc) goto fail;
    }
    const uint8_t *header=cmp+spec.definition.header_offset;
    rc=messiah_actor_position_init(&a.position,header,542,spawn);if (rc) goto fail;
    if (a.actor.has_ai) {rc=messiah_ai_init(header,542,serial,&a.ai);if (rc) goto fail;}
    rc=messiah_model_instance_create_for_actor(model,&spec,&a.actor,quality,limit-locals,&a.model_instance);
    if (rc) goto fail;
    a.scene=scene;a.serial=serial;
    a.orientation[0]=a.orientation[4]=a.orientation[8]=1;
    for (size_t i=0;i<w->capacity;++i) if (!w->slots[i].handle) {
        w->slots[i].state=a;w->slots[i].handle=w->next++;
        ++w->count;*handle=w->slots[i].handle;return 0;
    }
    rc=-2;
fail:
    release(&a);return rc;
}

int messiah_world_actor_prepare_animation(MessiahWorldActors *w,uint64_t handle,
    const uint8_t *cmp,size_t size,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || a->animation_ready || !random || !cmp || !action || !archive ||
        action->id!=a->actor.current_action || action->record_offset>size ||
        size-action->record_offset<52) return -1;
    const uint8_t *record=cmp+action->record_offset;
    if ((record[0]|(uint16_t)record[1]<<8)!=action->id) return -1;
    MessiahActionAnimations resources={0};
    int rc=messiah_action_animations_build(cmp,size,action,archive,&resources);
    if (rc && rc!=-2) return -1;
    if (resources.part_count>limit/sizeof(*resources.parts)) return -2;
    size_t bytes=resources.part_count*sizeof(*resources.parts);
    if (resources.group_count>(limit-bytes)/sizeof(*resources.groups)) return -2;
    if (!resources.group_count) return -1;
    resources.parts=calloc(resources.part_count,sizeof(*resources.parts));
    resources.groups=calloc(resources.group_count,sizeof(*resources.groups));
    if (!resources.parts || !resources.groups) {rc=-3;goto done;}
    resources.part_capacity=resources.part_count;resources.group_capacity=resources.group_count;
    rc=messiah_action_animations_build(cmp,size,action,archive,&resources);if (rc) goto done;
    MessiahAnimationRandom next=*random;size_t selected;uint8_t ordinal=0;
    rc=messiah_action_animation_select(resources.groups,resources.group_count,&next,
        combined_class,a->actor.core.flags,&selected,&ordinal);
    if (rc || selected==SIZE_MAX) {rc=-1;goto done;}
    const MessiahModelInstanceView *instance=messiah_model_instance_get(a->model_instance);
    const MessiahModelView *model=messiah_model_get(instance->model);
    const MessiahAnimationSequence *sequence=&resources.groups[selected].sequence;
    float height,scale;memcpy(&height,model->geometry+8,sizeof height);
    if (sequence->sample_count!=model->node_count ||
        messiah_pose_animation_scale(height,sequence,&scale)) {rc=-1;goto done;}
    a->animations=resources;memcpy(a->action_record,record,52);
    a->selected_group=selected;a->animation_ordinal=ordinal;a->animation_scale=scale;
    a->animation_ready=1;*random=next;return 0;
done:
    free(resources.parts);free(resources.groups);return rc;
}
