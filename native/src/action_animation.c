#include "messiah_action_animation.h"
#include <string.h>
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
