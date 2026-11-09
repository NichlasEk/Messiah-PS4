#include "messiah_object_queue.h"
#include <string.h>
int messiah_object_queue_add(MessiahObjectQueue *q,uint64_t owner,uint64_t object,
    const float position[3],uint32_t flags) {
    if (!q || q->count>q->capacity || (q->capacity && !q->entries)) return -1;
    for (size_t i=0;i<q->count;++i) if (q->entries[i].object==object) return 0;
    if (q->count==q->capacity) return -2;
    MessiahObjectQueueEntry entry={0};entry.owner=owner;entry.object=object;entry.flags=flags;
    if (position) {memcpy(entry.position,position,sizeof entry.position);entry.position_known=1;}
    q->entries[q->count++]=entry;return 0;
}
void messiah_object_queue_clear(MessiahObjectQueue *q) {if (q) q->count=0;}
