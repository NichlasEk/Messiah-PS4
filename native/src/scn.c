#include "messiah_scn.h"
#include <string.h>
#include <math.h>
#include <float.h>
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
int messiah_scn_spawn_index(const MessiahScn *view,size_t *out) {
    if (!view || !out || !view->data || view->size!=8+(size_t)view->count*36) return -1;
    for (size_t i=0;i<view->count;++i) {
        MessiahScnEntry entry;
        if (messiah_scn_entry(view,i,&entry)) return -1;
        if (entry.initial_spawn) { *out=i;return 0; }
    }
    return 1;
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

int messiah_scn_object_eligible(uint32_t flags,int32_t category) {
    if (category < -1 || category>255) return -1;
    if (flags&0x10c000) return 0;
    if ((flags&0x15c4) && category<0) return -4;
    if ((flags&0x400) && category!=4) return 0;
    if ((flags&0x11c4) && (category==2 || category==7 || category==11)) return 0;
    return 1;
}
int messiah_scn_object_candidates(const MessiahSceneObjectRegistry *registry,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,int32_t category,
    size_t budget,uint8_t *slots,size_t capacity,size_t *count) {
    if (!registry || (!scenes && scene_count) || !count || (!slots && capacity) || category < -1 || category>255) return -1;
    uint8_t next[128];size_t found=0;
    for (size_t i=0;i<128;++i) {
        if (!budget) return -2;
        --budget;if (!registry->scene[i]) continue;
        const MessiahSceneObjectSnapshot *scene=NULL;
        for (size_t j=0;j<scene_count;++j) {
            if (!budget) return -2;
            --budget;
            if (scenes[j].scene==registry->scene[i]) {if (scene) return -1;scene=scenes+j;}
        }
        if (!scene) return -4;
        if (!scene->enabled || !scene->loaded || !registry->object[i]) continue;
        if (scene->count && !scene->objects) return -1;
        const MessiahSceneObjectRegistration *object=NULL;
        for (size_t j=0;j<scene->count;++j) {
            if (!budget) return -2;
            --budget;
            if (scene->objects[j].token==registry->object[i]) {if (object) return -1;object=scene->objects+j;}
        }
        if (!object) return -4;
        int allowed=messiah_scn_object_eligible(object->flags,category);
        if (allowed<0) return allowed;
        if (allowed) {if (found==capacity) return -2;next[found++]=(uint8_t)i;}
    }
    if (found) memcpy(slots,next,found);
    *count=found;return 0;
}

int messiah_scn_object_rank(const float position[3],const float origin[3],
    const float facing[3],int32_t mode,size_t slot,MessiahSceneObjectAim *aim) {
    if (!position || !origin || !facing || !aim || slot>=128 ||
        !isfinite(aim->angle_limit) || !isfinite(aim->distance_squared_limit)) return -1;
    float delta[3]={0},direction[3]={0};
    for (unsigned i=0;i<3;++i) {
        if (mode<0 && i==1) continue;
        if (!isfinite(position[i]) || !isfinite(origin[i]) || !isfinite(facing[i])) return -1;
        long double value=(long double)position[i]-origin[i];
        if (fabsl(value)>FLT_MAX) return -1;
        delta[i]=(float)value;
    }
    long double squared=(long double)delta[2]*delta[2];
    if (mode>=0) squared+=(long double)delta[1]*delta[1];
    squared+=(long double)delta[0]*delta[0];
    double distance=(double)squared;
    long double dot=1;
    if (squared!=0) {
        long double inverse=1.0L/sqrtl(squared);
        for (unsigned i=0;i<3;++i) direction[i]=(float)((long double)delta[i]*inverse);
        dot=(long double)direction[2]*facing[2];
        if (mode>=0) dot+=(long double)direction[1]*facing[1];
        dot+=(long double)direction[0]*facing[0];
        if (dot>1) dot=1;
        if (dot<-1) dot=-1;
    }
    long double x=-dot,y=sqrtl((1+x)*(1-x)),angle;
#if defined(__i386__) || defined(__x86_64__)
    __asm__("fpatan" : "=t"(angle) : "0"(x),"u"(y) : "st(1)");
#else
    angle=atan2l(y,x);
#endif
    angle*=57.29577951307855;
    angle*=11.377778053283691f;
    angle=fabsl(angle*0.087890625f);
    double score=(double)angle;
    /* Original compares the unspilled angle to the stored bound. */
    if ((long double)aim->angle_limit<angle || distance>=aim->distance_squared_limit) return 0;
    aim->angle_limit=score;aim->selected=slot;return 1;
}

int messiah_scn_object_select(const MessiahSceneObjectRegistry *registry,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,int32_t category,
    const float origin[3],const float facing[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim) {
    if (!aim || !origin || !facing) return -1;
    uint8_t slots[128];size_t count=0;
    int rc=messiah_scn_object_candidates(registry,scenes,scene_count,category,lookup_budget,slots,128,&count);
    if (rc) return rc;
    MessiahSceneObjectAim next=*aim;
    for (size_t i=0;i<count;++i) {
        const MessiahSceneObjectSnapshot *scene=NULL;size_t slot=slots[i];
        for (size_t j=0;j<scene_count;++j) {
            if (!rank_budget) return -2;
            --rank_budget;
            if (scenes[j].scene==registry->scene[slot]) {scene=scenes+j;break;}
        }
        if (!scene || !scene->positions) return -4;
        for (size_t j=0;j<scene->count;++j) {
            if (!rank_budget) return -2;
            --rank_budget;
            if (scene->objects[j].token!=registry->object[slot]) continue;
            rc=messiah_scn_object_rank(scene->positions[j],origin,facing,mode,slot,&next);
            if (rc<0) return rc;
            break;
        }
    }
    *aim=next;return 0;
}

static void object_cross(const float a[3],const float b[3],float out[3]) {
    out[0]=(float)((long double)a[1]*b[2]-(long double)a[2]*b[1]);
    out[1]=(float)((long double)a[2]*b[0]-(long double)a[0]*b[2]);
    out[2]=(float)((long double)a[0]*b[1]-(long double)a[1]*b[0]);
}
int messiah_scn_object_frame(const float position[3],const float reference[3],float matrix[12]) {
    if (!position || !reference || !matrix) return -1;
    for (size_t i=0;i<3;++i) if (!isfinite(position[i]) || !isfinite(reference[i])) return -1;
    float next[12],direction[3],up[3]={0,1,0};memcpy(next,matrix,sizeof next);
    direction[0]=(float)((long double)position[0]-reference[0]);
    direction[1]=(float)((long double)position[1]-reference[1]);
    long double z=(long double)position[2]-reference[2];
    long double squared=(long double)direction[0]*direction[0]+z*z;
    squared+=(long double)direction[1]*direction[1];
    if (!(squared>0) || !isfinite(squared)) return -1;
    long double inverse=1/sqrtl(squared);
    direction[2]=(float)z;
    for (size_t i=0;i<3;++i) direction[i]=(float)((long double)direction[i]*inverse);
    object_cross(direction,up,next);
    object_cross(direction,next,next+6);
    memcpy(next+3,direction,sizeof direction);
    for (size_t i=0;i<9;++i) if (!isfinite(next[i])) return -1;
    memcpy(matrix,next,sizeof next);return 0;
}
