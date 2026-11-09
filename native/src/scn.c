#include "messiah_scn.h"
#include <string.h>
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
int messiah_scn_open(const void *data,size_t size,MessiahScn *out) {
    const uint8_t *p=data;
    if (!p || !out || size<8 || u16(p+2)!=127) return -1;
    uint16_t count=u16(p);
    if (size!=8+(size_t)count*36) return -1;
    for (size_t i=0;i<count;++i) {
        const uint8_t *name=p+8+i*36+4;
        if (!name[0] || !memchr(name,0,16)) return -1;
    }
    *out=(MessiahScn){p,size,count};return 0;
}
int messiah_scn_entry(const MessiahScn *view,size_t index,MessiahScnEntry *out) {
    if (!view || !view->data || !out || index>=view->count ||
        view->size!=8+(size_t)view->count*36) return -1;
    const uint8_t *p=view->data+8+36*index;
    if (!p[4] || !memchr(p+4,0,16)) return -1;
    MessiahScnEntry next={0};next.id=u16(p);next.owner_flags=u16(p+2);
    memcpy(next.filename,p+4,16);
    next.initial_spawn=p[20];next.initial_load=p[21];next.enabled=p[22];next.serialized_loaded=p[23];
    memcpy(next.opaque,p+24,4);next.serialized_model=u32(p+28);next.serialized_next=u32(p+32);
    *out=next;return 0;
}
int messiah_scn_initial(const MessiahScn *view,size_t index,size_t selected,MessiahScnInitial *out) {
    MessiahScnInitial next={0};
    if (!out || !view || (selected!=SIZE_MAX && selected>=view->count) ||
        messiah_scn_entry(view,index,&next.entry)) return -1;
    next.entry.opaque[1]=255;
    if (selected!=SIZE_MAX) next.entry.initial_spawn=next.entry.initial_load=index==selected;
    next.next=index+1<view->count?index+1:SIZE_MAX;
    *out=next;return 0;
}

int messiah_scn_lookup(void *context,const uint8_t *name,size_t length,uint32_t *token) {
    const MessiahScnRegistry *registry=context;
    if (!registry || !token || (!name && length) || registry->count>UINT32_MAX ||
        (registry->count && !registry->entries) || (length && memchr(name,0,length))) return -1;
    size_t base=0;
    while (base<length && name[base]!='.') ++base;
    size_t current=registry->head,budget=registry->budget;
    while (current!=SIZE_MAX) {
        if (current>=registry->count) return -1;
        if (!budget--) return -2;
        const MessiahScnInitial *entry=registry->entries+current;
        const char *end=memchr(entry->entry.filename,0,16);
        if (!end) return -1;
        size_t candidate=0;
        while (entry->entry.filename+candidate<end && entry->entry.filename[candidate]!='.') ++candidate;
        if (base && base==candidate && !memcmp(name,entry->entry.filename,base)) {
            *token=(uint32_t)current+1;return 0;
        }
        current=entry->next;
    }
    *token=0;return 0;
}

int messiah_scn_load(MessiahScnInitial *state,int32_t budget,
    const MessiahScnLoadServices *services,int32_t *used) {
    if (!state || !services || !services->advance || !used) return -1;
    MessiahScnInitial next=*state;int32_t work=0;int ready=0;
    if (services->advance(services->context,&next,budget,&work,&ready)) return -1;
    next.loaded=ready!=0;
    if (ready) {
        if (!services->finish || !services->restore) return -1;
        next.loaded=0;next.entry.enabled=0;
        if (services->finish(services->context,&next)) return -1;
        next.loaded=1;next.entry.enabled=0;
        if (services->restore(services->context,&next)) return -1;
    }
    *state=next;*used=work;return 0;
}

int messiah_scn_objects_register(MessiahSceneObjectRegistry *registry,uint32_t scene,
    MessiahSceneObjectRegistration *objects,size_t count,size_t budget,size_t *added) {
    if (!registry || !scene || (!objects && count) || !added) return -1;
    MessiahSceneObjectRegistry next=*registry;size_t inserted=0;
    for (size_t i=0;i<count;++i) {
        if (!budget) return -2;
        --budget;if (!objects[i].token) return -1;
        if (!(objects[i].flags&0x1d44)) continue;
        for (size_t j=0;j<128;++j) {
            if (!budget) return -2;
            --budget;
            if (!next.object[j]) {
                next.object[j]=objects[i].token;next.scene[j]=scene;++inserted;break;
            }
        }
    }
    size_t remaining=inserted;
    for (size_t i=0;i<count && remaining;++i) if (objects[i].flags&0x1d44) {
        objects[i].state=0;--remaining;
    }
    *registry=next;*added=inserted;return 0;
}
int messiah_scn_objects_remove(MessiahSceneObjectRegistry *registry,uint32_t scene) {
    if (!registry || !scene) return -1;
    for (size_t i=0;i<128;++i) if (registry->scene[i]==scene)
        registry->object[i]=registry->scene[i]=0;
    return 0;
}
