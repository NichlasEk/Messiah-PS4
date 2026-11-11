#include "messiah_attachment.h"
int messiah_attachment_apply(MessiahAttachmentActor *a,size_t count,
    size_t heads[2],size_t parent,size_t child,int32_t mode,size_t player,
    int32_t player_attachment,size_t budget) {
    if (!a || !heads || parent>=count || child>=count || parent==child ||
        count>SIZE_MAX/sizeof *a || (player!=SIZE_MAX && player>=count)) return -1;
    if (count>budget) return -2;
    if (child==player && player_attachment>=0) return -4;
    size_t child_seen=0;
    for (size_t list=0;list<2;++list) {
        size_t previous=SIZE_MAX,steps=0;
        for (size_t i=heads[list];i!=SIZE_MAX;i=a[i].next) {
            if (i>=count || ++steps>count || a[i].previous!=previous ||
                ((a[i].type&8)!=0)!=(list!=0)) return -1;
            if (i==child) ++child_seen;
            previous=i;
        }
    }
    if (child_seen!=1) return -1;
    for (size_t i=0;i<count;++i) {
        if (a[i].attached==child) return -1;
        size_t steps=0;
        for (size_t link=i;link!=SIZE_MAX;link=a[link].attached)
            if (link>=count || ++steps>count) return -1;
    }
    /* The child may not bring an existing chain that the original overwrite
     * would orphan; attachment callers must detach it explicitly first. */
    if (a[child].attached!=SIZE_MAX) return -1;
    a[child].source=parent;
    a[child].attached=a[parent].attached;
    a[child].mode=(uint16_t)mode;
    a[child].state|=0x10000;
    if (a[child].type&16) a[child].state&=~UINT32_C(0x100);
    a[parent].attached=child;
    for (unsigned k=0;k<3;++k) a[child].rotation_delta[k]=0;
    if (mode<0) a[child].orientation_source=parent;
    size_t next=a[child].next,previous=a[child].previous;
    if (next!=SIZE_MAX) a[next].previous=previous;
    if (previous!=SIZE_MAX) a[previous].next=next;
    else heads[(a[child].type&8)!=0]=next;
    return 0;
}
