#include "messiah_cmp.h"
#include <string.h>

typedef struct {
    const uint8_t *data; size_t size, at;
    MessiahCmpStats *stats; MessiahCmpVisitor visit; void *context;
    MessiahCmpProgramInfo current, *info;
    size_t ordinal;
    uint16_t sub_id; size_t *sub_ordinal;
    int32_t actor_id; MessiahCmpActor *actor;
} Reader;
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static unsigned u16(const uint8_t *p) { return p[0] | (unsigned)p[1]<<8; }
static const uint8_t *take(Reader *r, size_t n) {
    if (n > r->size-r->at) return NULL;
    const uint8_t *p = r->data+r->at; r->at += n; return p;
}
static int skip(Reader *r, uint32_t count, size_t stride) {
    if (count > (r->size-r->at)/stride) return -1;
    r->at += (size_t)count*stride; return 0;
}
static int event(Reader *r, unsigned kind, size_t start, uint32_t count) {
    return r->visit && r->visit(r->context,kind,start,r->at-start,count) ? -1 : 0;
}
static int variables(Reader *r, uint32_t count) {
    size_t start = r->at;
    if (skip(r,count,8)) return -1;
    for (uint32_t i=0;i<count;++i) {
        unsigned type=r->data[start+(size_t)i*8+2];
        if ((type==2 || type==5) && !take(r,12)) return -1;
    }
    return 0;
}
static int program(Reader *r, uint32_t count) {
    size_t start=r->at;
    if (r->info && r->stats->programs==r->ordinal) *r->info=r->current;
    if (r->sub_ordinal && *r->sub_ordinal==SIZE_MAX && r->current.owner_kind==6 &&
        u16(r->data+r->current.owner_offset)==r->sub_id) *r->sub_ordinal=r->stats->programs;
    if (count > (r->size-r->at)/32) return -1;
    for (uint32_t i=0;i<count;++i) {
        size_t command_start=r->at;
        const uint8_t *node=take(r,32);
        if (!node) return -1;
        ++r->stats->commands;
        if ((node[10]&0x88)==0x88 && !take(r,u32(node+12))) return -1;
        uint32_t nargs=u32(node+16);
        if (nargs > (r->size-r->at)/32) return -1;
        for (uint32_t j=0;j<nargs;++j) {
            size_t operation_start=r->at;
            const uint8_t *arg=take(r,32);
            if (!arg) return -1;
            ++r->stats->operations;
            if (arg[1]==255) {
                if (!take(r,u32(arg+12)) || !take(r,u32(arg+4))) return -1;
            } else if ((arg[1]&0x88)==0x88 && !take(r,u32(arg+12))) return -1;
            if (arg[0]==32) { if (skip(r,u32(arg+16),6)) return -1; }
            else if ((arg[0]==18 && u16(arg+10)==8) ||
                     ((arg[0]==27 || arg[0]==78) && !arg[1])) {
                if (!take(r,24)) return -1;
            }
            if (event(r,MESSIAH_CMP_OPERATION,operation_start,0)) return -1;
        }
        if (event(r,MESSIAH_CMP_COMMAND,command_start,nargs)) return -1;
    }
    ++r->stats->programs;
    return event(r,MESSIAH_CMP_PROGRAM,start,count);
}
static int scan(const uint8_t *data, size_t size, MessiahCmpStats *stats,
                MessiahCmpVisitor visitor, void *context, size_t ordinal, MessiahCmpProgramInfo *info,
                uint16_t sub_id,size_t *sub_ordinal,int32_t actor_id,MessiahCmpActor *actor) {
    if (!data || !stats || size<44) return -1;
    memset(stats,0,sizeof(*stats));
    Reader r={.data=data,.size=size,.stats=stats,.visit=visitor,.context=context,.info=info,.ordinal=ordinal,
              .sub_id=sub_id,.sub_ordinal=sub_ordinal,.actor_id=actor_id,.actor=actor};
    const uint8_t *header=take(&r,44);
    for (unsigned i=0;i<11;++i) stats->header[i]=u32(header+i*4);
    const uint32_t *h=stats->header;
    if (skip(&r,h[0],264) || skip(&r,h[1],516) || skip(&r,h[2],103)) return -1;
    for (uint32_t i=0;i<h[3];++i) {
        const uint8_t *p=take(&r,542);
        if (!p || !take(&r,u32(p))) return -1;
    }
    for (uint32_t i=0;i<h[4];++i) {
        const uint8_t *p=take(&r,52);
        if (!p || (u32(p+44) && !take(&r,36))) return -1;
        uint32_t children=u32(p+32);
        if (children>(r.size-r.at)/28) return -1;
        for (uint32_t j=0;j<children;++j) {
            const uint8_t *child=take(&r,28);
            if (!child || !take(&r,u32(child))) return -1;
        }
        if (skip(&r,u32(p+40),2)) return -1;
    }
    for (uint32_t i=0;i<h[5];++i) {
        size_t owner=r.at;
        const uint8_t *p=take(&r,28);
        if (!p) return -1;
        if (r.actor && r.actor->descriptor_offset==SIZE_MAX) {
            unsigned raw=u16(p+6);
            int32_t id=raw<32768?(int32_t)raw:(int32_t)raw-65536;
            if (id==r.actor_id) {
                r.actor->descriptor_offset=owner;
                r.actor->program_ordinal=stats->programs;
                r.actor->actor_id=(int16_t)id;
                r.actor->header_id=(uint16_t)u16(p+4);
                r.actor->field8=(uint16_t)u16(p+8);
                r.actor->field10=(uint16_t)u16(p+10);
            }
        }
        r.current=(MessiahCmpProgramInfo){owner,r.at,u16(p+14),5,i};
        if (!p || variables(&r,u16(p+14)) || program(&r,u32(p+20))) return -1;
    }
    for (uint32_t i=0;i<h[6];++i) {
        size_t owner=r.at;
        const uint8_t *p=take(&r,28);
        if (!p) return -1;
        r.current=(MessiahCmpProgramInfo){owner,r.at,0,6,i};
        if (!p || (u32(p) && program(&r,u32(p+12)))) return -1;
    }
    size_t global_offset=r.at;
    const uint8_t *global=take(&r,28);
    if (!global) return -1;
    r.current=(MessiahCmpProgramInfo){global_offset,r.at,u32(global+4),0,0};
    if (!global || variables(&r,u32(global+4)) || program(&r,u32(global+12))) return -1;
    if (skip(&r,h[7],256) || !take(&r,h[8])) return -1;
    for (uint32_t i=0;i<h[9];++i) {
        const uint8_t *p=take(&r,8);
        if (!p || !take(&r,u32(p))) return -1;
    }
    if (!take(&r,h[10]) || r.at!=size) return -1;
    return 0;
}
int messiah_cmp_scan(const uint8_t *data,size_t size,MessiahCmpStats *stats,
                     MessiahCmpVisitor visitor,void *context) {
    return scan(data,size,stats,visitor,context,0,NULL,0,NULL,0,NULL);
}
int messiah_cmp_program_info(const uint8_t *data,size_t size,size_t ordinal,
                             MessiahCmpProgramInfo *info) {
    if (!info) return -1;
    MessiahCmpStats stats; MessiahCmpProgramInfo found={0};
    if (scan(data,size,&stats,NULL,NULL,ordinal,&found,0,NULL,0,NULL) || ordinal>=stats.programs) return -1;
    *info=found; return 0;
}
int messiah_cmp_find_subroutine(const uint8_t *data,size_t size,uint16_t id,size_t *ordinal) {
    if (!ordinal) return -1;
    size_t found=SIZE_MAX; MessiahCmpStats stats;
    if (scan(data,size,&stats,NULL,NULL,0,NULL,id,&found,0,NULL) || found==SIZE_MAX) return -1;
    *ordinal=found; return 0;
}

typedef struct {
    const uint8_t *data;
    size_t ordinal, current, pending_operations;
    MessiahCmpProgram *output;
    int found;
} ProgramLoader;
static int load_event(void *context, unsigned kind, size_t offset, size_t length, uint32_t count) {
    ProgramLoader *loader=context;
    MessiahCmpProgram *p=loader->output;
    if (loader->current==loader->ordinal) {
        if (kind==MESSIAH_CMP_OPERATION) {
            size_t i=p->operation_count++;
            if (i<p->operation_capacity) p->operations[i]=(MessiahCmpSpan){offset,length};
            ++loader->pending_operations;
        } else if (kind==MESSIAH_CMP_COMMAND) {
            if (loader->pending_operations!=count) return -1;
            size_t i=p->command_count++;
            if (i<p->command_capacity) {
                memcpy(p->records+i*32,loader->data+offset,32);
                p->commands[i]=(MessiahCmpCommand){{offset,length},p->operation_count-count,count};
            }
            loader->pending_operations=0;
        } else if (kind==MESSIAH_CMP_PROGRAM) {
            if (p->command_count!=count || loader->pending_operations) return -1;
            p->serialized=(MessiahCmpSpan){offset,length}; loader->found=1;
        }
    }
    if (kind==MESSIAH_CMP_PROGRAM) ++loader->current;
    return 0;
}
int messiah_cmp_load_program(const uint8_t *data, size_t size, size_t ordinal,
                             MessiahCmpProgram *program) {
    if (!program || program->command_capacity>SIZE_MAX/32 ||
        program->command_capacity>SIZE_MAX/sizeof(MessiahCmpCommand) ||
        program->command_capacity>SIZE_MAX/sizeof(MessiahCommandLinks) ||
        program->operation_capacity>SIZE_MAX/sizeof(MessiahCmpSpan) ||
        (program->command_capacity && (!program->records || !program->links || !program->commands)) ||
        (program->operation_capacity && !program->operations)) return -1;
    program->command_count=program->operation_count=0;
    program->serialized=(MessiahCmpSpan){0,0};
    ProgramLoader loader={data,ordinal,0,0,program,0};
    MessiahCmpStats stats;
    if (messiah_cmp_scan(data,size,&stats,load_event,&loader) || !loader.found) return -1;
    if (program->command_count>program->command_capacity || program->operation_count>program->operation_capacity)
        return -2;
    return messiah_program_links(program->records,program->command_count*32,
                                  program->links,program->command_capacity);
}

int messiah_cmp_sounds(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count) {
    MessiahCmpStats stats;
    if (!table || !count || messiah_cmp_scan(data,size,&stats,NULL,NULL)) return -1;
    MessiahCmpSpan next={44,(size_t)stats.header[0]*264};
    for(size_t i=0;i<stats.header[0];++i)
        if (!memchr(data+44+i*264,0,120)) return -1;
    *table=next;*count=stats.header[0];return 0;
}
int messiah_cmp_particles(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count) {
    MessiahCmpStats stats;
    if (!table || !count || messiah_cmp_scan(data,size,&stats,NULL,NULL)) return -1;
    MessiahCmpSpan next={44+(size_t)stats.header[0]*264,(size_t)stats.header[1]*516};
    *table=next;*count=stats.header[1];return 0;
}
int messiah_cmp_lights(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count) {
    MessiahCmpStats stats;
    if (!table || !count || messiah_cmp_scan(data,size,&stats,NULL,NULL)) return -1;
    MessiahCmpSpan next={44+(size_t)stats.header[0]*264+(size_t)stats.header[1]*516,
        (size_t)stats.header[2]*103};
    *table=next;*count=stats.header[2];return 0;
}
int messiah_cmp_find_header(const uint8_t *data,size_t size,uint16_t id,MessiahCmpSpan *header) {
    MessiahCmpStats stats;
    if (!header || messiah_cmp_scan(data,size,&stats,NULL,NULL)) return -1;
    size_t offset=44+(size_t)stats.header[0]*264+(size_t)stats.header[1]*516+
        (size_t)stats.header[2]*103;
    for (uint32_t i=0;i<stats.header[3];++i) {
        size_t length=542+(size_t)u32(data+offset);
        if (u16(data+offset+4)==id) { *header=(MessiahCmpSpan){offset,length};return 0; }
        offset+=length;
    }
    return -1;
}
int messiah_cmp_find_actor_program(const uint8_t *data,size_t size,int32_t id,size_t *ordinal) {
    MessiahCmpStats stats;MessiahCmpActor found={.descriptor_offset=SIZE_MAX};
    if (!ordinal || scan(data,size,&stats,NULL,NULL,0,NULL,0,NULL,id,&found) ||
        found.descriptor_offset==SIZE_MAX) return -1;
    *ordinal=found.program_ordinal;return 0;
}
int messiah_cmp_find_actor(const uint8_t *data,size_t size,int32_t id,MessiahCmpActor *actor) {
    MessiahCmpStats stats;
    MessiahCmpActor found={.descriptor_offset=SIZE_MAX};
    if (!actor || scan(data,size,&stats,NULL,NULL,0,NULL,0,NULL,id,&found) ||
        found.descriptor_offset==SIZE_MAX) return -1;
    /* The complete scan validated these sections and all variable payloads. */
    size_t offset=44+(size_t)stats.header[0]*264+(size_t)stats.header[1]*516+
        (size_t)stats.header[2]*103;
    for (uint32_t i=0;i<stats.header[3];++i) {
        uint32_t payload=u32(data+offset);
        if (u16(data+offset+4)==found.header_id) {
            found.header_offset=offset;found.header_payload_size=payload;
            *actor=found;return 0;
        }
        offset+=542+(size_t)payload;
    }
    return -1;
}

int messiah_cmp_actions(const uint8_t *data,size_t size,MessiahCmpAction *actions,
    size_t capacity,size_t *count) {
    MessiahCmpStats stats;
    if (!count || (capacity && !actions) || messiah_cmp_scan(data,size,&stats,NULL,NULL)) return -1;
    if (capacity<stats.header[4]) { *count=stats.header[4];return -2; }
    size_t offset=44+(size_t)stats.header[0]*264+(size_t)stats.header[1]*516+(size_t)stats.header[2]*103;
    for (uint32_t i=0;i<stats.header[3];++i) offset+=542+(size_t)u32(data+offset);
    for (uint32_t i=0;i<stats.header[4];++i) {
        const uint8_t *record=data+offset;
        MessiahCmpAction action={offset,0,u32(record+40),u32(record+8),(uint16_t)u16(record),record[2]};
        offset+=52+(u32(record+44)?36:0);
        for (uint32_t j=0;j<u32(record+32);++j) offset+=28+(size_t)u32(data+offset);
        action.members_offset=offset;offset+=(size_t)action.member_count*2;
        actions[i]=action;
    }
    *count=stats.header[4];return 0;
}
static const MessiahCmpAction *find_action(const MessiahCmpAction *actions,size_t count,int32_t id) {
    for (size_t i=0;i<count;++i) if (actions[i].id==id) return actions+i;
    return NULL;
}
static int member_match(const uint8_t *data,size_t size,const MessiahCmpAction *action,
    uint16_t current,int *match) {
    if (action->members_offset>size || action->member_count>(size-action->members_offset)/2) return -1;
    *match=0;
    if (!action->member_count) return 0;
    for (size_t i=0;i<action->member_count;++i) {
        unsigned raw=u16(data+action->members_offset+i*2);
        if (raw==65535) return 0;
        int32_t id=raw<32768?(int32_t)raw:(int32_t)raw-65536;
        if (id==current) *match=1;
    }
    return -1; /* Original relies on a terminator; never read beyond the span. */
}
int messiah_cmp_action_match(const uint8_t *data,size_t size,const MessiahCmpAction *actions,
    size_t count,uint16_t query_id,uint16_t current_action,uint32_t actor_class,int32_t *value) {
    if (!data || !value || (count && !actions)) return -1;
    if (!query_id) { *value=0;return 0; }
    const MessiahCmpAction *action=find_action(actions,count,query_id);
    if (!action) return -1;
    int hit=0;
    if (action->type!=255) {
        if (member_match(data,size,action,current_action,&hit)) return -1;
    } else {
        if (action->members_offset>size || action->member_count>(size-action->members_offset)/2 || !action->member_count) return -1;
        int terminated=0;
        for (size_t i=0;i<action->member_count;++i) {
            unsigned raw=u16(data+action->members_offset+i*2);
            if (raw==65535) { terminated=1;break; }
            /* First list entry is sign-extended; the loop reload is unsigned. */
            int32_t id=(i || raw<32768)?(int32_t)raw:(int32_t)raw-65536;
            const MessiahCmpAction *member=find_action(actions,count,id);
            if (!member) return -1;
            if (!member->class_mask || (member->class_mask&actor_class)) {
                int match;
                if (member_match(data,size,member,current_action,&match)) return -1;
                hit|=match;
            }
        }
        if (!terminated) return -1;
    }
    *value=hit?query_id:0;return 0;
}
