#include "messiah_actor.h"
#include "messiah_dcr_model.h"
#include <math.h>
#include <string.h>
static uint16_t word(const uint8_t *p) { return (uint16_t)(p[0]|(unsigned)p[1]<<8); }
static uint32_t actor_integer_bits(double value) {
    uint64_t bits;memcpy(&bits,&value,8);
    uint32_t high=(uint32_t)(bits>>32),low=(uint32_t)bits,result=0;
    unsigned exponent=(high>>20)&0x7ff;
    if (exponent>0x3fe) {
        result=((high<<11)|(low>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
        if (high&UINT32_C(0x80000000)) result=0-result;
    }
    return result;
}
int32_t messiah_contact_distance_percent(float fraction) {
    uint32_t bits=actor_integer_bits((double)fraction*100);
    int32_t percent;memcpy(&percent,&bits,sizeof percent);
    return percent;
}
static int16_t ground_integer(double value) {
    unsigned short_value=actor_integer_bits(value)&65535;
    return (int16_t)(short_value<32768?(int)short_value:(int)short_value-65536);
}
int messiah_actor_ground_response(uint8_t action_flags,float gravity,float terminal,
    uint16_t feet_radius,float feet_offset,const MessiahActorGroundContact *contact,
    const MessiahActorGroundRay *ray,MessiahActorGroundMotion *state) {
    if (!contact || !state || !isfinite(contact->fraction) || contact->fraction<0 ||
        contact->fraction>1 || !isfinite(contact->normal_y) || !isfinite(feet_offset)) return -1;
    MessiahActorGroundMotion next=*state;
    for (unsigned j=0;j<3;++j)
        if (!isfinite(next.velocity[j]) || !isfinite(next.position[j])) return -1;
    long double threshold=((1.0L-contact->normal_y)+1.0L)*(long double)0.11;
    int grounded=threshold>=contact->fraction && (double)contact->normal_y>=0.7;
    float ground_y=contact->position[1];
    uint32_t query_flags=contact->flags;
    if (grounded) {
        if (next.velocity[1]<0) next.velocity[1]=0;
        if ((long double)contact->fraction<=(long double)0.11) next.flags|=0x80000;
    } else {
        if (action_flags&0x20) next.velocity[1]=0;
        else {
            if (!isfinite(terminal) || !isfinite(gravity)) return -1;
            if (next.velocity[1]>terminal)
                next.velocity[1]=(float)((long double)next.velocity[1]+gravity);
        }
    }
    if (grounded || contact->flags) {
        next.distance=ground_integer((double)(((long double)feet_radius-feet_offset)+
            (long double)20.0f*contact->fraction));
    } else {
        if (!ray) return -4;
        if (!isfinite(ray->position[1])) return -1;
        next.distance=ground_integer((double)((long double)next.position[1]-ray->position[1]));
        ground_y=(float)((long double)ray->position[1]+feet_radius);
        query_flags=ray->flags;
    }
    if (!isfinite(ground_y)) return -1;
    long double plane_y=(long double)ground_y-(long double)feet_radius*1.0L;
    next.plane[0]=0;next.plane[1]=1;next.plane[2]=0;
    next.plane[3]=(float)((0.0L-(plane_y+2.0L)*1.0L)-0.0L);
    if (!isfinite(next.plane[3])) return -1;
    for (unsigned j=0;j<3;++j) {
        next.position[j]=(float)((long double)next.position[j]+next.velocity[j]);
        if (!isfinite(next.position[j]) || !isfinite(next.velocity[j])) return -1;
    }
    if (query_flags&0x4000000) next.state|=0x20;
    *state=next;return 0;
}
int messiah_actor_type20_motion(uint8_t type,uint8_t action_flags,float gravity,
    float terminal_velocity,MessiahActorType20Motion *state) {
    if (!state || !(type&0x20)) return -1;
    MessiahActorType20Motion next=*state;
    next.flags&=~UINT32_C(0x180000);
    if (!(action_flags&0x20)) {
        if (!isfinite(gravity) || !isfinite(terminal_velocity)) return -1;
        for (unsigned j=0;j<3;++j)
            if (!isfinite(next.velocity[j]) || !isfinite(next.position[j])) return -1;
        if (gravity<0 ? terminal_velocity>next.velocity[1] : terminal_velocity<next.velocity[1])
            next.velocity[1]=(float)((long double)next.velocity[1]-
                (long double)gravity*3.3333332538604736328125L);
        for (unsigned j=0;j<3;++j) {
            next.position[j]=(float)((long double)next.position[j]+next.velocity[j]);
            if (!isfinite(next.position[j]) || !isfinite(next.velocity[j])) return -1;
        }
    }
    *state=next;return 0;
}
static int16_t signed_word(const uint8_t *p) {
    unsigned v=word(p);return (int16_t)(v<32768?(int)v:(int)v-65536);
}
static float real(const uint8_t *p) {
    uint32_t bits=(uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
    float v;memcpy(&v,&bits,4);return v;
}
int messiah_actor_core_from_header(const uint8_t *h,size_t size,MessiahActorCore *core) {
    if (!h || size<542 || !core) return -1;
    MessiahActorCore next=*core;
    next.flags|=0x100;next.header_flags=word(h+6);
    next.class_bits=(uint8_t)(next.header_flags&0x70);next.type=h[8];next.field213=h[30];
    next.body_radius=word(h+32);next.feet_radius=word(h+36);
    if (!next.feet_radius) next.feet_radius=next.body_radius;
    next.field1bc=signed_word(h+24);
    next.feet_offset=(float)signed_word(h+38);next.body_offset=(float)signed_word(h+34);
    if (next.type==0x20) next.scale=(float)((long double)h[9]*(long double)0.01);
    else {
        int value=h[9]<128?h[9]:(int)h[9]-256;
        next.scale=(float)((long double)value*(long double)0.009999999776482582f+1.0L);
    }
    next.gravity=real(h+40);next.terminal_velocity=real(h+44);
    if (!isfinite(next.gravity) || !isfinite(next.terminal_velocity)) return -1;
    next.field1c0=255;next.health=next.health_limit=signed_word(h+28);
    *core=next;return 0;
}
int messiah_actor_core_from_cmp(const uint8_t *data,size_t size,int32_t id,
    MessiahCmpActor *definition,MessiahActorCore *core) {
    MessiahCmpActor found;
    if (!definition || !core || messiah_cmp_find_actor(data,size,id,&found)) return -1;
    MessiahActorCore next=*core;
    if (messiah_actor_core_from_header(data+found.header_offset,size-found.header_offset,&next)) return -1;
    *definition=found;*core=next;return 0;
}

static uint32_t dword(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
int messiah_header_model_spec(const uint8_t *data,size_t size,uint16_t id,
    MessiahHeaderModelSpec *out) {
    if (!out || !data) return -1;
    uintptr_t source=(uintptr_t)data,target=(uintptr_t)out;
    if (target>=source ? target-source<size : source-target<sizeof *out) return -1;
    MessiahHeaderModelSpec next={0};
    if (messiah_cmp_find_header(data,size,id,&next.header)) return -1;
    const uint8_t *header=data+next.header.offset;
    next.header_id=id;next.model_path.offset=next.header.offset+542;
    const uint8_t *path=data+next.model_path.offset;
    const uint8_t *end=memchr(path,0,next.header.length-542);
    if (!end || end==path) return -1;
    next.model_path.length=(size_t)(end-path);
    for (unsigned i=0;i<3;++i) next.instance_capacity[i]=word(header+0x3c+2*i);
    next.shared_material_header=(int16_t)signed_word(header+0x34);
    next.resource_scale=real(header+0x30);
    if (!isfinite(next.resource_scale)) return -1;
    next.material_flags=messiah_model_material_flags_from_class(dword(header+0x104));
    *out=next;return 0;
}
int messiah_actor_model_chain(const uint8_t *data,size_t size,int32_t actor_id,
    MessiahHeaderModelSpec *chain,size_t capacity,size_t *count) {
    MessiahCmpActor actor;MessiahCmpStats stats;
    if (!count || (capacity && !chain) || messiah_cmp_scan(data,size,&stats,NULL,NULL) ||
        messiah_cmp_find_actor(data,size,actor_id,&actor)) return -1;
    /* At most header_count distinct nodes: exceeding it proves a cycle. */
    size_t total=0;uint16_t id=actor.header_id;
    MessiahHeaderModelSpec spec;
    for (;;) {
        if (total>=stats.header[3] || messiah_header_model_spec(data,size,id,&spec)) return -1;
        ++total;
        if (spec.shared_material_header<0) break;
        id=(uint16_t)spec.shared_material_header;
    }
    if (capacity<total) { *count=total;return -2; }
    id=actor.header_id;
    for (size_t i=0;i<total;++i) {
        if (messiah_header_model_spec(data,size,id,&spec)) return -1;
        chain[i]=spec;id=(uint16_t)spec.shared_material_header;
    }
    *count=total;return 0;
}
int messiah_actor_model_spec(const uint8_t *data,size_t size,int32_t id,
    MessiahActorModelSpec *out) {
    if (!out || !data) return -1;
    uintptr_t source=(uintptr_t)data,target=(uintptr_t)out;
    if (target>=source ? target-source<size : source-target<sizeof *out) return -1;
    MessiahActorModelSpec next={0};
    if (messiah_cmp_find_actor(data,size,id,&next.definition)) return -1;
    MessiahHeaderModelSpec resource;
    if (messiah_header_model_spec(data,size,next.definition.header_id,&resource)) return -1;
    next.model_path=resource.model_path;next.resource_scale=resource.resource_scale;
    next.material_flags=resource.material_flags;
    memcpy(next.instance_capacity,resource.instance_capacity,sizeof next.instance_capacity);
    next.shared_material_header=resource.shared_material_header;
    *out=next;return 0;
}

static int variables_from_cmp(const uint8_t *data,size_t size,size_t ordinal,
    MessiahActorVariables *variables,unsigned owner) {
    MessiahCmpProgramInfo info;
    size_t bytes,at;
    if (!variables || (variables->capacity && !variables->data) ||
        messiah_cmp_program_info(data,size,ordinal,&info) || info.owner_kind!=owner) return -1;
    if (info.variable_offset>size || info.variable_count>(size-info.variable_offset)/8) return -1;
    bytes=(size_t)info.variable_count*8;
    for (size_t i=0;i<info.variable_count;++i) {
        unsigned type=data[info.variable_offset+i*8+2];
        if (type==2 || type==5) {
            if (bytes>size-info.variable_offset || size-info.variable_offset-bytes<12) return -1;
            bytes+=12;
        }
    }
    if (bytes>UINT32_MAX) return -1;
    if (variables->capacity<bytes) {
        variables->size=bytes;variables->count=info.variable_count;return -2;
    }
    if (bytes) {
        uintptr_t source=(uintptr_t)data,target=(uintptr_t)variables->data;
        if (target>=source ? target-source<size : source-target<bytes) return -1;
        memcpy(variables->data,data+info.variable_offset,bytes);
    }
    at=(size_t)info.variable_count*8;
    for (size_t i=0;i<info.variable_count;++i) {
        uint8_t *entry=variables->data+i*8;
        if (entry[2]==2 || entry[2]==5) {
            for (unsigned j=0;j<4;++j) entry[4+j]=(uint8_t)(at>>(j*8));
            at+=12;
        }
    }
    variables->size=bytes;variables->count=info.variable_count;
    return 0;
}
int messiah_actor_variables_from_cmp(const uint8_t *data,size_t size,size_t ordinal,
    MessiahActorVariables *variables) {
    return variables_from_cmp(data,size,ordinal,variables,5);
}
int messiah_global_variables_from_cmp(const uint8_t *data,size_t size,size_t ordinal,
    MessiahActorVariables *variables) {
    return variables_from_cmp(data,size,ordinal,variables,0);
}
int messiah_actor_variable_vector(MessiahActorVariables *variables,size_t index,uint8_t **payload) {
    if (!variables || !payload || !variables->data || variables->size>variables->capacity ||
        variables->count>variables->size/8 || index>=variables->count) return -1;
    uint8_t *entry=variables->data+index*8;
    if (entry[2]!=2 && entry[2]!=5) return -1;
    size_t offset=dword(entry+4);
    if (offset<variables->count*8 || offset>variables->size || variables->size-offset<12) return -1;
    *payload=variables->data+offset;return 0;
}

int messiah_actor_instance_init(const uint8_t *data,size_t size,int32_t id,
    MessiahActorInstance *instance) {
    if (!instance) return -1;
    MessiahActorInstance next={0};
    next.variables=instance->variables;
    if (messiah_actor_core_from_cmp(data,size,id,&next.definition,&next.core)) return -1;
    int result=messiah_actor_variables_from_cmp(data,size,next.definition.program_ordinal,&next.variables);
    if (result==-2) {
        instance->variables.count=next.variables.count;
        instance->variables.size=next.variables.size;
        return -2;
    }
    if (result) return result;
    const uint8_t *descriptor=data+next.definition.descriptor_offset;
    next.core.header_flags|=4; /* Original442b25..442b3b. */
    /* New allocation4452bf..4452ca zeroes active_time(+190)/field214 too. */
    next.actor_flags=UINT32_C(0x2000000); /* Constructor4452f0..44530a after zeroing. */
    next.runtime_id=(int16_t)next.definition.actor_id; /* Original4452cc..4452d7. */
    next.state=next.definition.field8; /* Original442b37..442b42. */
    next.initial_action=next.definition.field10;
    /* 440a70 returns the selected action record;4456e1..4456e4 copy its ID.
     * This records constructor state only; no animation resources are loaded. */
    next.current_action=next.initial_action;
    next.has_ai=(next.core.type&0x18)!=0; /* Allocation branch442b51..442b59. */
    next.header_class=dword(data+next.definition.header_offset+0x104);
    if (next.has_ai) next.ai_class=next.header_class;
    next.field18e=descriptor[13];next.rank=descriptor[12];
    /* Model allocation442588..44259e sets RGB to1 before script calls. */
    for (unsigned i=0;i<3;++i) next.model.ambient[i]=1;
    *instance=next;return 0;
}

int messiah_actor_query(const MessiahActorInstance *actor,int16_t id,int32_t mask,int32_t *value) {
    uint32_t bits;
    if (!actor || !value) return -1;
    switch (id) {
    case 1: bits=actor->core.header_flags&8;break;
    case 2: bits=actor->core.header_flags&2;break;
    case 3: bits=actor->current_action;break;
    case 4: bits=actor->core.flags&(uint32_t)mask;break;
    case 7: bits=actor->state&(uint32_t)mask;break;
    case 16: bits=actor->active_time;break;
    case 22: bits=actor->core.header_flags&(uint32_t)mask;break;
    case 31: bits=actor->core.type;break;
    case 43: bits=actor->core.body_radius;break;
    case 45: *value=actor->runtime_id;return 0;
    case 46: bits=actor->core.feet_radius?actor->core.feet_radius:actor->core.body_radius;break;
    case 47: bits=actor->core.feet_radius?actor_integer_bits((double)((long double)actor->core.feet_offset-actor->core.feet_radius)):
        0u-(uint32_t)actor->core.body_radius;break;
    case 50: *value=actor->core.health;return 0;
    case 52: bits=actor->field214;break;
    case 66: bits=actor->header_class&(uint32_t)mask;break;
    case 67: bits=actor->actor_flags&(uint32_t)mask;break;
    default:return -1;
    }
    *value=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
    return 0;
}

int messiah_actor_action_query(const MessiahActorInstance *actor,const uint8_t *data,
    size_t size,const MessiahCmpAction *actions,size_t count,int32_t query_id,int32_t *value) {
    if (!actor || !value || query_id<0 || query_id>UINT16_MAX) return -1;
    if (!query_id) { *value=0;return 0; }
    if (!actor->has_ai) return -1;
    return messiah_cmp_action_match(data,size,actions,count,(uint16_t)query_id,
        actor->current_action,actor->ai_class,value);
}

int messiah_actor_flag(MessiahActorInstance *actor,uint16_t mode,uint32_t mask) {
    if (!actor) return -1;
    if (mode==8 || mode==36) actor->actor_flags|=mask;
    else if (mode==38) actor->actor_flags&=~mask;
    return 0;
}

int messiah_actor_direction(MessiahActorInstance *actor,uint32_t *linked_flags,
    uint16_t mode,uint32_t mask) {
    if (!actor || ((mode==42 || mode==43 || mode==44) && !linked_flags)) return -1;
    if (mode==8 || mode==36) actor->core.flags|=mask;
    else if (mode==38) actor->core.flags&=~mask;
    else if (mode==42) *linked_flags|=mask;
    else if (mode==43) *linked_flags&=~mask;
    else if (mode==44) actor->core.flags|=*linked_flags;
    return 0;
}

int messiah_actor_advance_counters(MessiahActorInstance *actor) {
    if (!actor) return -1;
    ++actor->active_time;
    actor->field214=(uint16_t)(actor->field214+1u);
    return 0;
}

int messiah_actor_state(MessiahActorInstance *actor,const uint32_t *linked_state,
    uint16_t mode,uint32_t mask,uint32_t replacement) {
    if (!actor || (mode==44 && !linked_state)) return -1;
    actor->field214=0;
    if (mode==8) actor->state=mask;
    else if (mode==36) actor->state|=mask;
    else if (mode==38) actor->state&=~mask;
    else if (mode==39) actor->state=(actor->state&~mask)|replacement;
    else if (mode==44) actor->state|=*linked_state;
    return 0;
}

int messiah_actor_position_init(MessiahActorPosition *out,const uint8_t *header,
    size_t size,const float spawn[3]) {
    if (!out || !header || size<542 || !spawn) return -1;
    float point[3];
    for (unsigned i=0;i<3;++i) {
        if (!isfinite(spawn[i])) return -1;
        point[i]=spawn[i];
    }
    if (header[8]&8) {
        int32_t adjustment=(int32_t)word(header+32)-signed_word(header+34)+5;
        point[1]=(float)((long double)point[1]+adjustment);
        if (!isfinite(point[1])) return -1;
    }
    MessiahActorPosition next={0};
    for (unsigned i=0;i<5;++i) memcpy(next.positions[i],point,sizeof(point));
    next.valid=1;*out=next;return 0;
}
