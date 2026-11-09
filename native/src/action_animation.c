#include "messiah_action_animation.h"
#include <string.h>
#include <math.h>
static uint32_t u32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static int32_t i32(const uint8_t *p) {
    uint32_t n=u32(p); return n<=INT32_MAX ? (int32_t)n : -1-(int32_t)(UINT32_MAX-n);
}
int messiah_action_animations_build(const uint8_t *data, size_t size,
    const MessiahCmpAction *action, const MessiahAnimationArchive *archive,
    MessiahActionAnimations *out) {
    if (!data || !action || !archive || !out || action->record_offset>size ||
        size-action->record_offset<52 || (out->part_capacity && !out->parts) ||
        (out->group_capacity && !out->groups)) return -1;
    const uint8_t *record=data+action->record_offset;
    size_t start=action->record_offset+52;
    if (u32(record+44)) {
        if (size-start<36) return -1;
        start+=36;
    }
    size_t count=u32(record+32), groups=0;
    if (count>(size-start)/28) return -1;
    /* First pass validates payloads and determines exact capacities. */
    size_t offset=start; const uint8_t *previous=NULL;
    for (size_t i=0;i<count;++i) {
        if (size-offset<28) return -1;
        const uint8_t *child=data+offset;
        size_t length=u32(child); offset+=28;
        if (!length || length>size-offset || !memchr(data+offset,0,length)) return -1;
        if (!previous || child[4]!=previous[4] || u32(child+12)!=u32(previous+12) ||
            u32(child+16)!=u32(previous+16)) ++groups;
        previous=child;offset+=length;
    }
    if (out->part_capacity<count || out->group_capacity<groups) {
        out->part_count=count;out->group_count=groups;return -2;
    }
    offset=start; size_t group_index=0; uint32_t accumulator=0, duration=0;
    MessiahActionAnimationGroup *group=NULL;
    for (size_t i=0;i<count;++i) {
        const uint8_t *child=data+offset;offset+=28;
        if (messiah_animation_find(archive,(const char *)(data+offset),out->parts+i)) return -1;
        offset+=u32(child);
        if (!group || group->threshold!=child[4] || group->class_filter!=u32(child+12) ||
            group->flag_filter!=u32(child+16)) {
            group=out->groups+group_index++;
            *group=(MessiahActionAnimationGroup){0};
            group->first_part=i;group->threshold=child[4];group->range_end=255;
            group->class_filter=u32(child+12);group->flag_filter=u32(child+16);
            group->speed=((uint32_t)child[6]<<16)/100;
            group->sound_id=i32(child+20);group->flags=record[3];
            accumulator=0;duration=0;
        }
        ++group->part_count;
        duration=(duration+out->parts[i].field0)&UINT16_MAX;
        accumulator+=duration; /* Original adds the full merged length here. */
        if (child[5]) group->range_end=(uint8_t)accumulator;
        else group->range_start=(uint8_t)(accumulator-1);
    }
    for (size_t i=0;i<groups;++i) {
        group=out->groups+i;
        if (messiah_animation_sequence_open(&group->sequence,out->parts+group->first_part,
                                             group->part_count)) return -1;
    }
    out->part_count=count;out->group_count=groups;return 0;
}
uint32_t messiah_animation_random_next(MessiahAnimationRandom *state) {
    uint32_t a=state->words[2], b=state->words[1];
    uint32_t c=(a^b)+state->words[0];
    a-=b^c;
    state->words[0]=c;state->words[1]=b+a+c;state->words[2]=a;
    return a>>17;
}
int messiah_action_animation_select(const MessiahActionAnimationGroup *groups, size_t count,
    MessiahAnimationRandom *random, uint32_t actor_class, uint32_t actor_flags,
    size_t *selected, uint8_t *ordinal) {
    if (!selected || !ordinal || (count && (!groups || !random))) return -1;
    if (!count) { *selected=SIZE_MAX;return 0; }
    /* x87 product is stored as double before original truncation. Both inputs
     * and product are exact in double and the result lies in [0,255). */
    uint32_t threshold=(uint32_t)((double)messiah_animation_random_next(random)*
                                  (double)0.007782219909131527f);
    size_t i=0;
    for (;i<count;++i) {
        const MessiahActionAnimationGroup *g=groups+i;
        if (g->threshold>=threshold &&
            (g->class_filter==UINT32_MAX || (g->class_filter&actor_class)==g->class_filter) &&
            (g->flag_filter==UINT32_MAX || (g->flag_filter&actor_flags)==g->flag_filter)) break;
    }
    *selected=i<count?i:SIZE_MAX;*ordinal=(uint8_t)i;return 0;
}
static int32_t signed32(uint32_t n) {
    return n<=INT32_MAX ? (int32_t)n : -1-(int32_t)(UINT32_MAX-n);
}
static uint32_t original_integer(double value) {
    uint64_t bits;memcpy(&bits,&value,8);
    uint32_t hi=(uint32_t)(bits>>32),lo=(uint32_t)bits,result=0;
    unsigned exponent=(hi>>20)&0x7ff;
    if (exponent>0x3fe)
        result=((hi<<11)|(lo>>21)|UINT32_C(0x80000000))>>((0x41e - exponent)&31);
    return hi&UINT32_C(0x80000000) ? 0-result : result;
}
static int16_t signed16(const uint8_t *p) {
    uint32_t n=p[0]|(uint32_t)p[1]<<8;
    return (int16_t)(n<32768 ? (int32_t)n : (int32_t)n-65536);
}
int messiah_animation_transition(MessiahAnimationPlayback *state, const uint8_t *next,
    const MessiahActionAnimationGroup *group, uint16_t radius, int16_t offset,
    MessiahAnimationTransitionEffect *effect) {
    if (!state || !state->action || !next || !group || !effect || next[2]>=128) return -1;
    MessiahAnimationPlayback value=*state;
    MessiahAnimationTransitionEffect e={0};
    if (value.group && !value.blend_left) {
        /* Arithmetic right shift represented explicitly for negative phases. */
        value.previous_frame=value.phase ? (uint16_t)(value.phase>>16) :
                                            (uint16_t)(value.group->sequence.field0-1);
        value.previous_group=value.group;
        value.blend_left=value.blend_total=next[2];
    }
    if ((value.action[3]&8) && (next[3]&8)) {
        if (!value.group || !value.group->sequence.field0) return -1;
        uint32_t old_length=value.group->sequence.field0,new_length=group->sequence.field0;
        uint32_t delta=value.phase-((uint32_t)value.action[4]<<16);
        if (signed32(delta)<0) delta+=old_length<<16;
        long double phase=(long double)signed32(delta)/old_length;
        phase*=new_length;phase+=(uint32_t)next[4]<<16;
        value.phase=original_integer((double)phase);
        uint32_t end=new_length<<16;
        if (signed32(value.phase)>signed32(end)) value.phase-=end;
    } else value.phase=0;
    if (next[20] && next[20]!=100) {
        long double scaled=(long double)next[20]*(long double)0.009999999776482582f;
        scaled*=radius;
        value.body_radius=(uint16_t)original_integer((double)scaled);
        int32_t difference=(int32_t)value.body_radius-radius;
        int32_t factor=next[21]<128?next[21]:(int32_t)next[21]-256;
        long double adjusted=(long double)difference*(long double)0.009999999776482582f;
        adjusted*=factor;adjusted+=offset;
        value.body_offset=(float)adjusted;
    } else { value.body_radius=radius;value.body_offset=offset; }
    int16_t rotation=signed16(next+6);
    if (rotation && rotation!=signed16(value.action+6)) {
        e.rotate=1;e.radians=(float)((long double)rotation*(long double)0.017453292519944444);
        double sine=(double)sinl((long double)e.radians);
        float cosine=(float)cosl((long double)e.radians);
        memset(value.rotation,0,sizeof(value.rotation));
        value.rotation[0]=value.rotation[8]=cosine;
        value.rotation[2]=(float)-sine;value.rotation[6]=(float)sine;
        value.rotation[4]=1;
    }
    value.action=next;value.group=group;value.model_flags|=1;
    value.current_action=(uint16_t)(next[0]|(uint16_t)next[1]<<8);
    *state=value;*effect=e;return 0;
}
int messiah_actor_spawn_action(MessiahActorInstance *actor, MessiahAnimationPlayback *playback,
    MessiahAnimationRandom *random, uint32_t requested, const uint8_t *next,
    const MessiahActionAnimations *resources, uint32_t combined_class, uint16_t radius,
    int16_t offset, uint16_t *previous, uint8_t *ordinal) {
    if (!actor || !previous || !ordinal) return -1;
    if (!requested || ((actor->state&0x400000) && actor->core.health>0)) return 0;
    if (requested==actor->current_action) { *previous=actor->current_action;return 0; }
    if (!next || requested!=(uint32_t)(next[0]|(uint32_t)next[1]<<8) || u32(next+44)) return -1;
    uint32_t mask=u32(next+8),cls=actor->has_ai?actor->ai_class:0;
    if (mask && (!(mask&~UINT32_C(0x6000)&cls) || !(mask&UINT32_C(0x6000)&cls))) {
        *previous=actor->current_action;return 0;
    }
    if (!playback || !random || !resources || resources->group_count>resources->group_capacity ||
        !resources->group_count || !resources->groups || next[2]>=128 ||
        playback->current_action!=actor->current_action) return -1;
    MessiahAnimationPlayback value=*playback;
    MessiahAnimationRandom rng=*random;
    uint8_t index=*ordinal;size_t selected;
    if (messiah_action_animation_select(resources->groups,resources->group_count,&rng,
        combined_class,actor->core.flags,&selected,&index) || selected==SIZE_MAX) return -1;
    MessiahAnimationTransitionEffect effect;
    if (messiah_animation_transition(&value,next,resources->groups+selected,radius,offset,&effect)) return -1;
    *previous=actor->current_action;*ordinal=index;*playback=value;*random=rng;
    actor->current_action=value.current_action;actor->core.body_radius=value.body_radius;
    actor->core.body_offset=value.body_offset;actor->actor_flags|=0x10000;
    return 0;
}

int messiah_animation_clock_step(MessiahAnimationClock *clock,
    const MessiahActionAnimationGroup *group,const uint8_t *action,
    MessiahAnimationClockEffect *effect) {
    if (!clock || !effect || (group && !action)) return -1;
    /* 447dcd..447dd5: no group returns before phase or flag updates. */
    if (!group) { *effect=(MessiahAnimationClockEffect){0};return 0; }
    MessiahAnimationClock next=*clock;MessiahAnimationClockEffect e={0};
    if (!(next.state&0x10000)) {
        double phase=(double)((int64_t)signed32(next.phase)+(int64_t)group->speed);
        next.phase=original_integer(phase);
    }
    next.state&=~UINT32_C(0x10000);
    uint32_t end=(uint32_t)group->sequence.field0<<16;
    if (signed32(next.phase)>=signed32(end)) {
        e.ended=1;e.release_constraint=(next.state&0x200)!=0;
        e.rotation_degrees=signed16(action+12);
        next.events|=8;next.state&=~UINT32_C(0x200);
        next.core_flags&=~UINT32_C(0x8000000);
        uint32_t mask=u32(action+28);
        if ((mask&0x8000000) && mask!=UINT32_MAX) next.phase=end-65536;
        else next.phase=next.phase-end+((uint32_t)group->range_start<<16);
        if (group->sequence.field0==1) next.core_flags|=UINT32_C(0x8000000);
    }
    *clock=next;*effect=e;return 0;
}

int messiah_animation_pose_bind(MessiahAnimationPlayback *playback,
    MessiahAnimationPoseBinding *binding) {
    if (!playback || !binding || (playback->blend_left && !playback->blend_total)) return -1;
    MessiahAnimationPlayback next=*playback;MessiahAnimationPoseBinding b=*binding;
    b.first=next.group;b.second=next.previous_group;
    b.packed_frame=next.phase;b.second_frame=next.previous_frame;
    if (next.blend_left) {
        b.blend=(float)((long double)next.blend_left/next.blend_total);
        --next.blend_left;
    } else next.previous_group=NULL;
    *playback=next;*binding=b;return 0;
}

int messiah_animation_frame_query(size_t node_count,uint32_t phase,
    const uint32_t *linked_phase,int32_t *value) {
    if (!value || (!node_count && !linked_phase)) return -1;
    uint32_t word=(node_count?phase:*linked_phase)>>16;
    *value=word<32768?(int32_t)word:(int32_t)word-65536;return 0;
}
